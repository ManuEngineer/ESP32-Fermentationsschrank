#include <unity.h>

#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "big_endian_codec.hpp"
#include "byte_buffer.hpp"
#include "authentication_records.hpp"
#include "configuration_bootstrap_store.hpp"
#include "configuration_bootstrap_codec.hpp"
#include "configuration_graph_codec.hpp"
#include "configuration_graph_store.hpp"
#include "configuration_limits.hpp"
#include "configuration_mutation_coordinator.hpp"
#include "configuration_recovery_service.hpp"
#include "configuration_service.hpp"
#include "configuration_storage_contract.hpp"
#include "run_persistence_coordinator.hpp"
#include "secure_random_source.hpp"
#include "state_store.hpp"
#include "storage_envelope.hpp"
#include "time_zone_resolver.hpp"
#include "touch_calibration.hpp"

namespace fermentation {
class ConfigurationGraphStoreTestAccess {
   public:
    static void setInitialFixture(ConfigurationGraphStore& store,
                                  const ServiceConfiguration& fixture) {
        store.initialServiceFixture_ = fixture;
    }
};
class ConfigurationServiceTestAccess {
   public:
    static void setStateRevision(ConfigurationService& service,
                                 std::uint64_t value) {
        const std::lock_guard<std::mutex> lock(service.stateMutex_);
        service.stateRevision_ = value;
    }
    static void setMode(ConfigurationService& service,
                        ConfigurationServiceMode mode) {
        const std::lock_guard<std::mutex> lock(service.stateMutex_);
        service.mode_ = mode;
    }
};
}  // namespace fermentation

namespace {

std::string legacyBootstrapBytes(
    std::uint64_t epoch, std::uint64_t sequence,
    fermentation::ConfigurationBootstrapState state) {
    device_platform::ByteWriter payload(
        fermentation::configuration_limits::
            kConfigurationBootstrapSchema1PayloadBytes);
    TEST_ASSERT_TRUE(device_platform::big_endian::writeUint32(
        payload, fermentation::kConfigurationStorageFormatVersion1.value()));
    TEST_ASSERT_TRUE(device_platform::big_endian::writeUint8(
        payload, static_cast<std::uint8_t>(state)));
    std::string bytes;
    TEST_ASSERT_TRUE(
        device_platform::encodeEnvelope(
            {fermentation::configuration_storage_contract::
                 kConfigurationBootstrapRecordType,
             fermentation::kConfigurationBootstrapSchemaVersion1,
             device_platform::StorageEpoch{epoch}, sequence, std::nullopt,
             payload.takeBytes()},
            bytes,
            fermentation::configuration_limits::
                kMaximumConfigurationBootstrapSchema1EnvelopeBytes) ==
        device_platform::EnvelopeEncodeStatus::Success);
    return bytes;
}

class LocalStore final : public device_platform::IStateStore {
   public:
    struct Event {
        bool isWrite;
        std::string key;
    };

    device_platform::StateStoreWriteStatus write(
        const device_platform::StateStoreKey& key,
        const std::string& value) override {
        ++writeCount_;
        writeKeys_.push_back(key.bytes());
        events_.push_back({true, key.bytes()});
        const auto fault = writeFaults_.find(key.bytes());
        if (fault == writeFaults_.end()) {
            values_[key.bytes()] = value;
            return device_platform::StateStoreWriteStatus::Success;
        }
        if (fault->second.commit) {
            values_[key.bytes()] = value;
        }
        if (fault->second.readbackFault.has_value()) {
            readFaults_[key.bytes()] = *fault->second.readbackFault;
        }
        return fault->second.status;
    }

    device_platform::StateStoreReadResult read(
        const device_platform::StateStoreKey& key,
        std::size_t maxBytes) const override {
        ++readCount_;
        readKeys_.push_back(key.bytes());
        events_.push_back({false, key.bytes()});
        const auto fault = readFaults_.find(key.bytes());
        if (fault != readFaults_.end()) {
            return {fault->second, {}};
        }
        const auto countFault = readCountFaults_.find(key.bytes());
        if (countFault != readCountFaults_.end()) {
            auto& state = countFault->second;
            if (state.occurrencesSeen >= state.occurrencesBeforeFault) {
                return {state.status, {}};
            }
            ++state.occurrencesSeen;
        }
        const auto found = values_.find(key.bytes());
        if (found == values_.end()) {
            return {device_platform::StateStoreReadStatus::NotFound, {}};
        }
        if (found->second.size() > maxBytes) {
            return {device_platform::StateStoreReadStatus::CapacityError, {}};
        }
        return {device_platform::StateStoreReadStatus::Success, found->second};
    }

    void put(std::string key, std::string value) {
        values_[std::move(key)] = std::move(value);
    }
    void erase(const char* key) { values_.erase(key); }
    void faultWrite(std::string key,
                    device_platform::StateStoreWriteStatus status, bool commit,
                    bool armReadError = false) {
        TEST_ASSERT_FALSE(
            commit &&
            (status == device_platform::StateStoreWriteStatus::WriteError ||
             status == device_platform::StateStoreWriteStatus::CapacityError));
        writeFaults_[std::move(key)] = {
            status, commit,
            armReadError
                ? std::optional<
                      device_platform::
                          StateStoreReadStatus>{device_platform::
                                                    StateStoreReadStatus::
                                                        ReadError}
                : std::nullopt};
    }
    void faultWriteReadback(
        std::string key, device_platform::StateStoreWriteStatus status,
        bool commit, device_platform::StateStoreReadStatus readbackFault) {
        TEST_ASSERT_FALSE(
            commit &&
            (status == device_platform::StateStoreWriteStatus::WriteError ||
             status == device_platform::StateStoreWriteStatus::CapacityError));
        writeFaults_[std::move(key)] = {status, commit, readbackFault};
    }
    void faultRead(std::string key,
                   device_platform::StateStoreReadStatus status) {
        readFaults_[std::move(key)] = status;
    }
    // Lets the first `occurrencesBeforeFault` reads of this key succeed
    // normally, and only faults reads from that point on: needed to isolate
    // a store round's own re-read of a slot it already scanned (e.g.
    // writeBound()'s prior-slot read) from the earlier scan reads of the
    // exact same key within the same call.
    void faultReadAfterOccurrences(std::string key,
                                   device_platform::StateStoreReadStatus status,
                                   std::size_t occurrencesBeforeFault) {
        readCountFaults_[std::move(key)] = {status, occurrencesBeforeFault, 0U};
    }
    void clearFaults() {
        writeFaults_.clear();
        readFaults_.clear();
        readCountFaults_.clear();
    }
    [[nodiscard]] std::optional<std::string> value(const char* key) const {
        const auto found = values_.find(key);
        return found == values_.end()
                   ? std::optional<std::string>{}
                   : std::optional<std::string>{found->second};
    }
    [[nodiscard]] std::size_t writeCount() const { return writeCount_; }
    [[nodiscard]] std::size_t readCount() const { return readCount_; }
    [[nodiscard]] const std::vector<std::string>& readKeys() const {
        return readKeys_;
    }
    [[nodiscard]] const std::vector<std::string>& writeKeys() const {
        return writeKeys_;
    }
    [[nodiscard]] const std::vector<Event>& events() const { return events_; }

   private:
    struct WriteFault {
        device_platform::StateStoreWriteStatus status;
        bool commit;
        std::optional<device_platform::StateStoreReadStatus> readbackFault;
    };
    struct ReadCountFault {
        device_platform::StateStoreReadStatus status;
        std::size_t occurrencesBeforeFault;
        std::size_t occurrencesSeen;
    };
    mutable std::map<std::string, std::string> values_;
    std::map<std::string, WriteFault> writeFaults_;
    mutable std::map<std::string, device_platform::StateStoreReadStatus>
        readFaults_;
    mutable std::map<std::string, ReadCountFault> readCountFaults_;
    mutable std::size_t readCount_{0U};
    std::size_t writeCount_{0U};
    mutable std::vector<Event> events_;
    mutable std::vector<std::string> readKeys_;
    std::vector<std::string> writeKeys_;
};

class Resolver final : public device_platform::ITimeZoneResolver {
   public:
    device_platform::TimeZonePrepareResult prepare(
        const std::string& identifier) const override {
        if (identifier != "Europe/Zurich") {
            return {
                device_platform::TimeZonePrepareStatus::UnsupportedIdentifier,
                std::nullopt};
        }
        return {device_platform::TimeZonePrepareStatus::Success,
                device_platform::PreparedTimeZone{identifier, {}}};
    }
};

void eraseConfigurationGraphRecords(LocalStore& store) {
    for (const char* key :
         {"cr0", "cr1", "uc0", "uc1", "uc2", "uc3", "sc0", "sc1", "sc2", "sc3",
          "pc0", "pc1", "pc2", "pc3", "cm0", "cm1", "cm2"}) {
        store.erase(key);
    }
}

struct Fixture {
    LocalStore store;
    Resolver resolver;
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap{store};
    fermentation::ConfigurationGraphStore graph{store, resolver};
    fermentation::ConfigurationService service{coordinator, graph, resolver};
    std::unique_ptr<fermentation::ConfigurationRecoveryService> recovery =
        fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
};

void consumeAuthorizedRunEpochHandoff(Fixture& fixture,
                                      std::uint64_t targetEpoch) {
    auto proof = fixture.recovery->takeAuthorizedRunEpochHandoffProof();
    TEST_ASSERT_TRUE(proof.has_value());
    fermentation::RunPersistenceCoordinator runPersistence(
        fixture.store, device_platform::StorageEpoch{targetEpoch},
        fermentation::RunCheckpointSchedule{});
    auto prepared = runPersistence.prepareAuthorizedEpochHandoff(*proof);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::RunPersistenceResultStatus::Applied),
        static_cast<int>(prepared.persistenceResult.status));
    TEST_ASSERT_TRUE(prepared.evidence.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::RuntimeReady),
        static_cast<int>(
            fixture.recovery
                ->commitAuthorizedRunEpochHandoff(*proof, *prepared.evidence)
                .status));
    auto finalized = runPersistence.finalizeAuthorizedEpochHandoff(*proof);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::RunPersistenceResultStatus::Applied),
        static_cast<int>(finalized.persistenceResult.status));
    TEST_ASSERT_TRUE(finalized.evidence.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::RuntimeReady),
        static_cast<int>(
            fixture.recovery
                ->consumeAuthorizedRunEpochHandoff(*proof, *finalized.evidence)
                .status));
}

struct FreshBootResult {
    fermentation::ConfigurationRecoveryStatus status;
    std::uint64_t runtimeEpoch{0U};
};

FreshBootResult bootWithFreshServices(LocalStore& store, Resolver& resolver,
                                      bool repeatAuthorizedReset = false) {
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(store);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    auto recovery = fermentation::ConfigurationRecoveryService::create(
        store, bootstrap, graph, service, coordinator);
    auto result = recovery->boot();
    for (std::size_t attempt = 0U;
         attempt < 2U &&
         result.status != fermentation::ConfigurationRecoveryStatus::
                              FactoryInitializationCompleted &&
         result.status !=
             fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted &&
         result.status !=
             fermentation::ConfigurationRecoveryStatus::RuntimeReady;
         ++attempt) {
        result = recovery->boot();
    }
    std::uint64_t bootEpoch = 0U;
    if (result.status ==
        fermentation::ConfigurationRecoveryStatus::RuntimeReady) {
        auto bootRuntime = service.acquireRuntime();
        if (bootRuntime.status ==
            fermentation::RuntimeConfigurationReadStatus::RuntimeLeaseGranted) {
            bootEpoch = bootRuntime.lease.get().storageEpoch().value();
        }
    }
    if (repeatAuthorizedReset && bootEpoch == 1U) {
        result = recovery->beginAuthorizedFactoryReset();
        for (std::size_t attempt = 0U;
             attempt < 2U && result.status !=
                                 fermentation::ConfigurationRecoveryStatus::
                                     FactoryResetCompleted;
             ++attempt) {
            result = recovery->boot();
        }
    }
    auto runtime = service.acquireRuntime();
    return {result.status,
            runtime.status == fermentation::RuntimeConfigurationReadStatus::
                                  RuntimeLeaseGranted
                ? runtime.lease.get().storageEpoch().value()
                : 0U};
}

void test_factory_boot_uses_exactly_one_factory_read_per_known_key() {
    Fixture fixture;
    const auto result = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::Operational),
        static_cast<int>(fixture.service.mode()));
    auto runtime = fixture.service.acquireRuntime();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::RuntimeConfigurationReadStatus::RuntimeLeaseGranted),
        static_cast<int>(runtime.status));
    TEST_ASSERT_EQUAL_UINT64(1U, runtime.lease.get().storageEpoch().value());
    TEST_ASSERT_EQUAL_UINT32(
        4U, runtime.lease.get().programCatalog().programs.size());

    // Exactly the 19 known configuration/bootstrap keys are read, each
    // exactly once, with no write and no re-read of any of them before the
    // first Initializing write: the factory-novelty oracle's own 19 reads
    // are the only reads that happen before that write, and nothing
    // downstream (graph slot planning, the bootstrap write itself) re-scans
    // slots it already knows are empty.
    std::map<std::string, std::size_t> knownKeys;
    for (const auto* key : fermentation::configuration_storage_contract::
             kConfigurationBootstrapSlotKeys) {
        knownKeys[key] = 0U;
    }
    for (const auto* key : fermentation::configuration_storage_contract::
             kConfigurationRootSlotKeys) {
        knownKeys[key] = 0U;
    }
    for (const auto* key : fermentation::configuration_storage_contract::
             kConfigurationManifestSlotKeys) {
        knownKeys[key] = 0U;
    }
    for (const auto* key : fermentation::configuration_storage_contract::
             kUserConfigurationSlotKeys) {
        knownKeys[key] = 0U;
    }
    for (const auto* key : fermentation::configuration_storage_contract::
             kServiceConfigurationSlotKeys) {
        knownKeys[key] = 0U;
    }
    for (const auto* key : fermentation::configuration_storage_contract::
             kProgramCatalogSlotKeys) {
        knownKeys[key] = 0U;
    }
    TEST_ASSERT_EQUAL_UINT32(19U, knownKeys.size());

    std::size_t firstWriteIndex = fixture.store.events().size();
    for (std::size_t index = 0U; index < fixture.store.events().size();
         ++index) {
        if (fixture.store.events()[index].isWrite) {
            firstWriteIndex = index;
            break;
        }
    }
    TEST_ASSERT_TRUE(firstWriteIndex < fixture.store.events().size());
    TEST_ASSERT_EQUAL_UINT32(19U, static_cast<std::uint32_t>(firstWriteIndex));
    for (std::size_t index = 0U; index < firstWriteIndex; ++index) {
        const auto& event = fixture.store.events()[index];
        TEST_ASSERT_FALSE(event.isWrite);
        const auto found = knownKeys.find(event.key);
        TEST_ASSERT_TRUE(found != knownKeys.end());
        ++found->second;
    }
    for (const auto& [key, count] : knownKeys) {
        static_cast<void>(key);
        TEST_ASSERT_EQUAL_UINT32(1U, count);
    }
    for (const auto& key : fixture.store.writeKeys()) {
        TEST_ASSERT_NULL(std::strstr(key.c_str(), "auth"));
        TEST_ASSERT_NULL(std::strstr(key.c_str(), "secret"));
        TEST_ASSERT_NULL(std::strstr(key.c_str(), "credential"));
    }
}

void test_existing_bytes_without_bootstrap_are_not_factory_initialized() {
    Fixture fixture;
    fixture.store.put("pc2", "old-bytes");
    const auto result = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationIntegrityFailure),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT32(0U, fixture.store.writeCount());
}

void test_rootless_same_epoch_generation_is_integrity_failure() {
    Fixture fixture;
    std::string bytes;
    TEST_ASSERT_TRUE(device_platform::encodeEnvelope(
                         {fermentation::configuration_storage_contract::
                              kUserConfigurationRecordType,
                          1U, device_platform::StorageEpoch{1U}, 1U,
                          std::nullopt, "orphaned-user-record"},
                         bytes, 128U) ==
                     device_platform::EnvelopeEncodeStatus::Success);
    fixture.store.put("uc0", bytes);

    const auto result = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationIntegrityFailure),
        static_cast<int>(result.status));
    TEST_ASSERT_TRUE(result.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationSafetyProducer::
                             ConfigurationIntegrityFailure),
        static_cast<int>(*result.safetyProducer));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::NoRuntime),
        static_cast<int>(fixture.service.mode()));
}

void test_reboot_loads_initialized_graph() {
    LocalStore store;
    Resolver resolver;
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(recovery->boot().status));
    }
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(store);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    auto recovery = fermentation::ConfigurationRecoveryService::create(
        store, bootstrap, graph, service, coordinator);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::RuntimeReady),
        static_cast<int>(recovery->boot().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::Operational),
        static_cast<int>(service.mode()));
}

void test_authentication_bootstrap_migrates_schema2_once_and_binds_root() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    fermentation::AuthenticationRecordStore authStore(fixture.store);
    const auto resolved =
        fixture.recovery->resolveAuthenticationBootstrap(authStore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::AuthenticationBootstrapResolutionStatus::Ready),
        static_cast<int>(resolved.status));
    TEST_ASSERT_TRUE(resolved.context.has_value());
    TEST_ASSERT_TRUE(resolved.context->validFor(fixture.store));

    const auto bootstrap = fixture.bootstrap.scan();
    TEST_ASSERT_TRUE(bootstrap.loaded.has_value());
    TEST_ASSERT_EQUAL_UINT32(
        fermentation::kConfigurationBootstrapSchemaVersion3,
        bootstrap.loaded->record.schemaVersion);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthDomainHandoffState::Consumed),
        static_cast<int>(bootstrap.loaded->record.authDomainHandoff));
    TEST_ASSERT_EQUAL_UINT64(
        resolved.context->bootstrapSequence(),
        bootstrap.loaded->record.authHandoffSequence.value());

    const auto root = authStore.readRoot(device_platform::StorageEpoch{1U});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthenticationReadStatus::Success),
        static_cast<int>(root.status));
    TEST_ASSERT_TRUE(root.value.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthProvisioningState::Unprovisioned),
        static_cast<int>(root.value->state));
    TEST_ASSERT_EQUAL_UINT64(resolved.context->bootstrapSequence(),
                             root.value->bootstrapSequenceBinding);

    const auto writesBeforeRepeat = fixture.store.writeCount();
    const auto repeated =
        fixture.recovery->resolveAuthenticationBootstrap(authStore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::AuthenticationBootstrapResolutionStatus::Ready),
        static_cast<int>(repeated.status));
    TEST_ASSERT_EQUAL_UINT64(resolved.context->bootstrapSequence(),
                             repeated.context->bootstrapSequence());
    TEST_ASSERT_EQUAL_UINT32(writesBeforeRepeat, fixture.store.writeCount());
}

void test_authentication_handoff_waits_for_run_reset_and_rebinds_new_epoch() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    fermentation::AuthenticationRecordStore authStore(fixture.store);
    const auto initial =
        fixture.recovery->resolveAuthenticationBootstrap(authStore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::AuthenticationBootstrapResolutionStatus::Ready),
        static_cast<int>(initial.status));
    const auto reset = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(reset.status));
    const auto blocked =
        fixture.recovery->resolveAuthenticationBootstrap(authStore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthenticationBootstrapResolutionStatus::
                             RecoveryRequired),
        static_cast<int>(blocked.status));
    TEST_ASSERT_FALSE(blocked.context.has_value());

    auto proof = fixture.recovery->takeAuthorizedRunEpochHandoffProof();
    TEST_ASSERT_TRUE(proof.has_value());
    fermentation::RunPersistenceCoordinator runPersistence(
        fixture.store, device_platform::StorageEpoch{2U},
        fermentation::RunCheckpointSchedule{});
    auto prepared = runPersistence.prepareAuthorizedEpochHandoff(*proof);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::RunPersistenceResultStatus::Applied),
        static_cast<int>(prepared.persistenceResult.status));
    TEST_ASSERT_TRUE(prepared.evidence.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::RuntimeReady),
        static_cast<int>(
            fixture.recovery
                ->commitAuthorizedRunEpochHandoff(*proof, *prepared.evidence)
                .status));
    auto finalized = runPersistence.finalizeAuthorizedEpochHandoff(*proof);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::RunPersistenceResultStatus::Applied),
        static_cast<int>(finalized.persistenceResult.status));
    TEST_ASSERT_TRUE(finalized.evidence.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::RuntimeReady),
        static_cast<int>(
            fixture.recovery
                ->consumeAuthorizedRunEpochHandoff(*proof, *finalized.evidence)
                .status));

    const auto afterReset =
        fixture.recovery->resolveAuthenticationBootstrap(authStore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::AuthenticationBootstrapResolutionStatus::Ready),
        static_cast<int>(afterReset.status));
    TEST_ASSERT_EQUAL_UINT64(2U, afterReset.context->storageEpoch().value());
    TEST_ASSERT_NOT_EQUAL(initial.context->bootstrapSequence(),
                          afterReset.context->bootstrapSequence());
    const auto root = authStore.readRoot(device_platform::StorageEpoch{2U});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthenticationReadStatus::Success),
        static_cast<int>(root.status));
    TEST_ASSERT_EQUAL_UINT64(afterReset.context->bootstrapSequence(),
                             root.value->bootstrapSequenceBinding);
    TEST_ASSERT_EQUAL_UINT64(2U, root.value->authDomainGeneration);
}

void test_authorized_reset_recovers_indeterminate_handoff_and_corrupt_auth() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    fermentation::AuthenticationRecordStore authStore(fixture.store);
    fixture.store.faultWrite(fermentation::configuration_storage_contract::
                                 kAuthenticationRootStoreKey,
                             device_platform::StateStoreWriteStatus::WriteError,
                             false);
    const auto interrupted =
        fixture.recovery->resolveAuthenticationBootstrap(authStore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthenticationBootstrapResolutionStatus::
                             PersistenceFailure),
        static_cast<int>(interrupted.status));
    fixture.store.clearFaults();

    const auto indeterminate = fixture.bootstrap.scan();
    TEST_ASSERT_TRUE(indeterminate.loaded.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthDomainHandoffState::Indeterminate),
        static_cast<int>(indeterminate.loaded->record.authDomainHandoff));

    // The explicitly authorized full reset may discard old/corrupt auth data
    // only by advancing to a new StorageEpoch and reinitializing the handoff.
    fixture.store.put(fermentation::configuration_storage_contract::
                          kAuthenticationRootStoreKey,
                      "corrupt old auth root");
    fixture.store.put(
        fermentation::configuration_storage_contract::kAuthenticationStoreKey,
        "corrupt old credentials");
    const auto reset = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(reset.status));
    consumeAuthorizedRunEpochHandoff(fixture, 2U);

    const auto resolved =
        fixture.recovery->resolveAuthenticationBootstrap(authStore);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::AuthenticationBootstrapResolutionStatus::Ready),
        static_cast<int>(resolved.status));
    TEST_ASSERT_TRUE(resolved.context.has_value());
    const auto newRoot = authStore.readRoot(device_platform::StorageEpoch{2U});
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthenticationReadStatus::Success),
        static_cast<int>(newRoot.status));
    TEST_ASSERT_TRUE(newRoot.value.has_value());
    TEST_ASSERT_EQUAL_UINT64(resolved.context->bootstrapSequence(),
                             newRoot.value->bootstrapSequenceBinding);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::AuthenticationReadStatus::IntegrityFailure),
        static_cast<int>(
            authStore.readCredentials(device_platform::StorageEpoch{2U})
                .status));

    class UnusedAuthenticationKdf final
        : public fermentation::IAuthenticationKdf {
       public:
        bool derive(
            const std::string&, const fermentation::AuthVerifier&,
            std::array<std::uint8_t,
                       fermentation::kAuthenticationVerifierBytes>&) override {
            return false;
        }
    } kdf;
    class UnusedSecureRandom final
        : public device_platform::ISecureRandomSource {
       public:
        bool fill(void*, std::size_t) override { return false; }
    } random;
    fermentation::AuthenticationDomain authentication(authStore, kdf, random);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::AuthBootstrapStatus::BootstrapAllowed),
        static_cast<int>(authentication.inspect(*resolved.context)));
}

void test_synthetic_factory_fixture_survives_boot_and_authorized_reset() {
    using namespace fermentation;
    Fixture fixture;
    ServiceConfiguration config;
    ActuatorPlannerParameters p;
    p.switchingWindowMillis = 10000U;
    p.minimumOnMillis = 2000U;
    p.minimumOffMillis = 1000U;
    p.polarityDeadTimeMillis = 3000U;
    p.pulseAccumulatorCapMillis = 10000U;
    p.counterDirectionConfirmationQuoteThreshold = 0.5;
    p.counterDirectionConfirmationDurationMillis = 2000U;
    p.requestWatchdogMillis = 60000U;
    p.outerFanPostRunMillis = 5000U;
    p.innerFanPostRunMillis = 0U;
    config.actuatorPlannerParameters = p;
    config.innerFanMode = InnerFanDraftMode::AlwaysOn;
    ConfigurationGraphStoreTestAccess::setInitialFixture(fixture.graph, config);
    TEST_ASSERT_TRUE(
        fixture.recovery->boot().status ==
        ConfigurationRecoveryStatus::FactoryInitializationCompleted);
    {
        const auto runtime = fixture.service.acquireRuntime();
        TEST_ASSERT_TRUE(configurationContentEquals(
            runtime.lease.get().serviceConfiguration(), config));
    }
    TEST_ASSERT_TRUE(fixture.recovery->beginAuthorizedFactoryReset().status ==
                     ConfigurationRecoveryStatus::FactoryResetCompleted);
    const auto runtime = fixture.service.acquireRuntime();
    TEST_ASSERT_EQUAL_UINT64(2U, runtime.lease.get().storageEpoch().value());
    TEST_ASSERT_TRUE(configurationContentEquals(
        runtime.lease.get().serviceConfiguration(), config));
}

void test_factory_reset_advances_epoch_and_preserves_touch_key() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    fixture.store.put("touch-calibration", "sentinel");
    const auto reset = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(reset.status));
    auto runtime = fixture.service.acquireRuntime();
    TEST_ASSERT_EQUAL_UINT64(2U, runtime.lease.get().storageEpoch().value());
    TEST_ASSERT_TRUE(fixture.store.value("touch-calibration").has_value());
    TEST_ASSERT_EQUAL_STRING("sentinel",
                             fixture.store.value("touch-calibration")->c_str());
}

// The plan (section 8) requires the touch calibration record to survive a
// normal factory reset while the configuration StorageEpoch advances. This
// exercises the real device_platform::TouchCalibrationStore/codec/envelope
// path (not just an arbitrary sentinel key) against the existing,
// unmodified authorized factory reset path - no new reset logic is added.
void test_factory_reset_preserves_real_touch_calibration_record() {
    constexpr char kBoardId[] = "esp32_32e_quad_mosfet_r1+ili9341+xpt2046";
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));

    device_platform::TouchCalibrationStore calibration(fixture.store);
    device_platform::TouchCalibrationModel model;
    model.a = 1.02;
    model.b = 0.01;
    model.c = -3.5;
    model.d = 0.0;
    model.e = 0.99;
    model.f = 2.5;
    model.boardControllerId = kBoardId;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            device_platform::TouchCalibrationWriteStatus::Committed),
        static_cast<int>(
            calibration
                .write(device_platform::TouchCalibrationSlot::Active, model,
                       /*recordSequence=*/1U)
                .status));

    const auto beforeReset = calibration.load(
        device_platform::TouchCalibrationSlot::Active, kBoardId);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            device_platform::TouchCalibrationLoadStatus::Available),
        static_cast<int>(beforeReset.status));

    const auto reset = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(reset.status));
    auto runtime = fixture.service.acquireRuntime();
    // The configuration StorageEpoch advanced...
    TEST_ASSERT_EQUAL_UINT64(2U, runtime.lease.get().storageEpoch().value());

    // ...but the touch calibration record, in its own independent
    // StorageEpoch namespace, is untouched: same status, same model, same
    // record sequence.
    const auto afterReset = calibration.load(
        device_platform::TouchCalibrationSlot::Active, kBoardId);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            device_platform::TouchCalibrationLoadStatus::Available),
        static_cast<int>(afterReset.status));
    TEST_ASSERT_TRUE(afterReset.record.has_value());
    TEST_ASSERT_TRUE(afterReset.record->model == model);
    TEST_ASSERT_EQUAL_UINT64(1U, afterReset.record->recordSequence);
}

// The reset preparation status is diagnostic detail.  The real recovery
// service deliberately removes its default status-derived producer when the
// old Operational runtime remains valid, including for statuses that would
// otherwise look fail-closed in isolation.
void test_reset_prepare_failure_keeps_operational_runtime_without_producer() {
    struct Case {
        const char* key;
        device_platform::RecordTypeId recordType;
        std::uint32_t schemaVersion;
        fermentation::ConfigurationRecoveryStatus expectedStatus;
    };
    const Case cases[]{
        {"uc0",
         fermentation::configuration_storage_contract::
             kUserConfigurationRecordType,
         1U,
         fermentation::ConfigurationRecoveryStatus::
             ConfigurationIntegrityFailure},
        {"uc0",
         fermentation::configuration_storage_contract::
             kUserConfigurationRecordType,
         4U,
         fermentation::ConfigurationRecoveryStatus::
             UnsupportedNewerConfigurationSchema},
    };

    for (const auto& item : cases) {
        Fixture fixture;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(fixture.recovery->boot().status));

        std::string bytes;
        TEST_ASSERT_TRUE(
            device_platform::encodeEnvelope(
                {item.recordType, item.schemaVersion,
                 device_platform::StorageEpoch{2U}, 1U, std::nullopt, "x"},
                bytes, 128U) == device_platform::EnvelopeEncodeStatus::Success);
        fixture.store.put(item.key, bytes);

        const auto result = fixture.recovery->beginAuthorizedFactoryReset();
        TEST_ASSERT_EQUAL_INT(static_cast<int>(item.expectedStatus),
                              static_cast<int>(result.status));
        TEST_ASSERT_FALSE(result.safetyProducer.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::Operational),
            static_cast<int>(fixture.service.mode()));
        const auto runtime = fixture.service.acquireRuntime();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::RuntimeConfigurationReadStatus::
                                 RuntimeLeaseGranted),
            static_cast<int>(runtime.status));
        TEST_ASSERT_EQUAL_UINT64(1U,
                                 runtime.lease.get().storageEpoch().value());
    }

    Fixture busyFixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(busyFixture.recovery->boot().status));
    const auto held = busyFixture.coordinator.tryAcquire();
    TEST_ASSERT_TRUE(held.lease.valid());
    const auto busy = busyFixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationMutationBusy),
        static_cast<int>(busy.status));
    TEST_ASSERT_FALSE(busy.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::Operational),
        static_cast<int>(busyFixture.service.mode()));
}

void test_root_unknown_new_is_resolved_without_publishing_early() {
    Fixture fixture;
    fixture.store.faultWrite(
        "cr0", device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
        true);
    const auto result = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::Operational),
        static_cast<int>(fixture.service.mode()));
}

void test_factory_boot_read_error_is_fail_closed() {
    Fixture fixture;
    fixture.store.faultRead("cm1",
                            device_platform::StateStoreReadStatus::ReadError);
    const auto result = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::PersistenceReadFailure),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_UINT32(0U, fixture.store.writeCount());
}

void test_initialization_resumes_after_each_definite_write_cut() {
    const char* keys[]{"cb0", "uc0", "sc0", "pc0", "cm0", "cr0", "cb1"};
    for (const auto* cutKey : keys) {
        Fixture fixture;
        fixture.store.faultWrite(
            cutKey, device_platform::StateStoreWriteStatus::WriteError, false);
        TEST_ASSERT_NOT_EQUAL(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(fixture.recovery->boot().status));
        fixture.store.clearFaults();
        const auto resumed = fixture.recovery->boot();
        TEST_ASSERT_EQUAL_INT_MESSAGE(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(resumed.status), cutKey);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::Operational),
            static_cast<int>(fixture.service.mode()));
    }
}

void test_root_unknown_old_requires_bound_resolution_before_retry() {
    Fixture fixture;
    fixture.store.faultWrite(
        "cr0", device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
        false);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationCommitIndeterminate),
        static_cast<int>(fixture.recovery->boot().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationServiceMode::CommitIndeterminate),
        static_cast<int>(fixture.service.mode()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationUnavailable),
        static_cast<int>(fixture.recovery->boot().status));
    fixture.store.clearFaults();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
}

void test_authorized_reset_without_runtime_recovers_missing_graph() {
    LocalStore store;
    Resolver resolver;
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(recovery->boot().status));
    }
    eraseConfigurationGraphRecords(store);
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(store);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    auto recovery = fermentation::ConfigurationRecoveryService::create(
        store, bootstrap, graph, service, coordinator);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationUnavailable),
        static_cast<int>(recovery->boot().status));
    const auto reset = recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(reset.status));
    const auto proof = recovery->takeAuthorizedRunEpochHandoffProof();
    TEST_ASSERT_TRUE(proof.has_value());
    TEST_ASSERT_EQUAL_UINT64(1U, proof->previousEpoch().value());
    TEST_ASSERT_EQUAL_UINT64(2U, proof->currentEpoch().value());
    TEST_ASSERT_FALSE(
        recovery->takeAuthorizedRunEpochHandoffProof().has_value());
    auto runtime = service.acquireRuntime();
    TEST_ASSERT_EQUAL_UINT64(2U, runtime.lease.get().storageEpoch().value());
}

void test_consumed_handoff_is_not_reauthorized_after_reboot() {
    LocalStore store;
    Resolver resolver;
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(recovery->boot().status));
        const auto reset = recovery->beginAuthorizedFactoryReset();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryResetCompleted),
            static_cast<int>(reset.status));
        auto proof = recovery->takeAuthorizedRunEpochHandoffProof();
        TEST_ASSERT_TRUE(proof.has_value());
        fermentation::RunPersistenceCoordinator runPersistence(
            store, device_platform::StorageEpoch{2U},
            fermentation::RunCheckpointSchedule{});
        auto prepared = runPersistence.prepareAuthorizedEpochHandoff(*proof);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::RunPersistenceResultStatus::Applied),
            static_cast<int>(prepared.persistenceResult.status));
        TEST_ASSERT_TRUE(prepared.evidence.has_value());
        const auto committed = recovery->commitAuthorizedRunEpochHandoff(
            *proof, *prepared.evidence);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationRecoveryStatus::RuntimeReady),
            static_cast<int>(committed.status));
        auto finalized = runPersistence.finalizeAuthorizedEpochHandoff(*proof);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::RunPersistenceResultStatus::Applied),
            static_cast<int>(finalized.persistenceResult.status));
        TEST_ASSERT_TRUE(finalized.evidence.has_value());
        const auto consumed = recovery->consumeAuthorizedRunEpochHandoff(
            *proof, *finalized.evidence);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationRecoveryStatus::RuntimeReady),
            static_cast<int>(consumed.status));
        const auto scan = bootstrap.scan();
        TEST_ASSERT_TRUE(scan.loaded.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::RunEpochHandoffState::Consumed),
            static_cast<int>(scan.loaded->record.handoff));
    }
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationRecoveryStatus::RuntimeReady),
            static_cast<int>(recovery->boot().status));
        TEST_ASSERT_FALSE(
            recovery->takeAuthorizedRunEpochHandoffProof().has_value());
    }
}

void test_split_store_and_coordinator_composition_is_rejected() {
    LocalStore store;
    LocalStore otherStore;
    Resolver resolver;
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationMutationCoordinator otherCoordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(otherStore);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    TEST_ASSERT_NULL(fermentation::ConfigurationRecoveryService::create(
                         store, bootstrap, graph, service, coordinator)
                         .get());
    fermentation::ConfigurationBootstrapStore matchingBootstrap(store);
    TEST_ASSERT_NULL(
        fermentation::ConfigurationRecoveryService::create(
            store, matchingBootstrap, graph, service, otherCoordinator)
            .get());
}

void test_reset_resumes_after_each_definite_write_cut() {
    const char* keys[]{"cb0", "uc0", "sc0", "pc0", "cm0", "cr0", "cb1"};
    for (const auto* cutKey : keys) {
        Fixture fixture;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(fixture.recovery->boot().status));
        fixture.store.faultWrite(
            cutKey, device_platform::StateStoreWriteStatus::WriteError, false);
        TEST_ASSERT_NOT_EQUAL(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryResetCompleted),
            static_cast<int>(
                fixture.recovery->beginAuthorizedFactoryReset().status));
        fixture.store.clearFaults();
        const auto resumed =
            std::string(cutKey) == "cb0"
                ? fixture.recovery->beginAuthorizedFactoryReset()
                : fixture.recovery->boot();
        TEST_ASSERT_EQUAL_INT_MESSAGE(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryResetCompleted),
            static_cast<int>(resumed.status), cutKey);
        auto runtime = fixture.service.acquireRuntime();
        TEST_ASSERT_EQUAL_UINT64(2U,
                                 runtime.lease.get().storageEpoch().value());
    }
}

void test_reset_keeps_retired_runtime_generation_until_last_reader_releases() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    std::vector<fermentation::RuntimeConfigurationReadLease> leases;
    for (std::size_t index = 0U; index < 8U; ++index) {
        auto read = fixture.service.acquireRuntime();
        TEST_ASSERT_TRUE(read.lease.valid());
        leases.push_back(std::move(read.lease));
    }
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(
            fixture.recovery->beginAuthorizedFactoryReset().status));
    TEST_ASSERT_EQUAL_UINT32(2U, fixture.service.fullModelGenerationCount());
    leases.clear();
    TEST_ASSERT_EQUAL_UINT32(1U, fixture.service.fullModelGenerationCount());
}

void test_state_revision_headroom_blocks_before_factory_write() {
    Fixture fixture;
    fermentation::ConfigurationServiceTestAccess::setStateRevision(
        fixture.service, std::numeric_limits<std::uint64_t>::max() - 2U);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::CounterOverflow),
        static_cast<int>(fixture.recovery->boot().status));
    TEST_ASSERT_EQUAL_UINT32(0U, fixture.store.writeCount());
}

void test_shared_mutation_lease_blocks_boot_and_reset_without_writes() {
    Fixture fixture;
    auto held = fixture.coordinator.tryAcquire();
    TEST_ASSERT_TRUE(held.lease.valid());
    // Fresh boot + Busy: no runtime exists yet, so the result must carry a
    // producer.
    const auto freshBusy = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationMutationBusy),
        static_cast<int>(freshBusy.status));
    TEST_ASSERT_TRUE(freshBusy.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationSafetyProducer::
                             ConfigurationUnavailable),
        static_cast<int>(*freshBusy.safetyProducer));
    TEST_ASSERT_EQUAL_UINT32(0U, fixture.store.writeCount());
    held.lease = fermentation::ConfigurationMutationLease{};
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    const auto writes = fixture.store.writeCount();
    auto heldAgain = fixture.coordinator.tryAcquire();
    // Operational reset + Busy: the old runtime remains exactly valid and
    // unaffected, so the result must carry no producer.
    const auto operationalBusy =
        fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationMutationBusy),
        static_cast<int>(operationalBusy.status));
    TEST_ASSERT_FALSE(operationalBusy.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_UINT32(writes, fixture.store.writeCount());
    auto runtime = fixture.service.acquireRuntime();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::RuntimeConfigurationReadStatus::RuntimeLeaseGranted),
        static_cast<int>(runtime.status));
}

// No-runtime reset + Busy: ResetEligibleNoRuntime carries no runtime either,
// so a concurrently busy coordinator must also produce a producer, matching
// the fresh-boot case rather than the operational-reset case above.
void test_no_runtime_reset_busy_carries_producer() {
    LocalStore store;
    Resolver resolver;
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(recovery->boot().status));
    }
    eraseConfigurationGraphRecords(store);
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(store);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    auto recovery = fermentation::ConfigurationRecoveryService::create(
        store, bootstrap, graph, service, coordinator);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationUnavailable),
        static_cast<int>(recovery->boot().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationServiceMode::ResetEligibleNoRuntime),
        static_cast<int>(service.mode()));
    auto held = coordinator.tryAcquire();
    TEST_ASSERT_TRUE(held.lease.valid());
    const auto writesBefore = store.writeCount();
    const auto result = recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationMutationBusy),
        static_cast<int>(result.status));
    TEST_ASSERT_TRUE(result.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationSafetyProducer::
                             ConfigurationUnavailable),
        static_cast<int>(*result.safetyProducer));
    TEST_ASSERT_EQUAL_UINT32(writesBefore, store.writeCount());
}

// The equivalent stale-binding check inside continueEpochBuild() (used by
// both the empty-store initialization path and the resume path) must fail
// closed exactly like the already-tested one in resolvePendingRoot():
// failRecovery(PublishContractViolation), RuntimeFailure, no normal
// runtime, ConfigurationIntegrityFailure producer. Both checks read the
// service's stateRevision/recoveryGeneration immediately before comparing
// them, so there is no reachable window in a single-threaded test to make
// them actually observe a foreign value; this is confirmed correct by
// matching the identical, already-covered pattern rather than by a
// dedicated reachability test (see
// test_stale_root_resolution_binding_fails_closed for the reachable sibling
// check).

void test_authorized_reset_recovers_corrupt_old_graph_without_reusing_slot() {
    LocalStore store;
    Resolver resolver;
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(recovery->boot().status));
    }
    store.put("pc0", "corrupt-old-catalog");
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(store);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    auto recovery = fermentation::ConfigurationRecoveryService::create(
        store, bootstrap, graph, service, coordinator);
    const auto writesBeforeBoot = store.writeCount();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationIntegrityFailure),
        static_cast<int>(recovery->boot().status));
    TEST_ASSERT_EQUAL_UINT32(writesBeforeBoot, store.writeCount());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(recovery->beginAuthorizedFactoryReset().status));
    TEST_ASSERT_EQUAL_STRING("corrupt-old-catalog",
                             store.value("pc0")->c_str());
    TEST_ASSERT_TRUE(store.value("pc1").has_value());

    fermentation::ConfigurationMutationCoordinator rebootCoordinator;
    fermentation::ConfigurationBootstrapStore rebootBootstrap(store);
    fermentation::ConfigurationGraphStore rebootGraph(store, resolver);
    fermentation::ConfigurationService rebootService(rebootCoordinator,
                                                     rebootGraph, resolver);
    auto rebootRecovery = fermentation::ConfigurationRecoveryService::create(
        store, rebootBootstrap, rebootGraph, rebootService, rebootCoordinator);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::RuntimeReady),
        static_cast<int>(rebootRecovery->boot().status));
    auto runtime = rebootService.acquireRuntime();
    TEST_ASSERT_EQUAL_UINT64(2U, runtime.lease.get().storageEpoch().value());
}

void test_initialization_root_unknown_is_resolved_new_on_later_call() {
    Fixture fixture;
    fixture.store.faultWrite(
        "cr0", device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
        true, true);
    const auto first = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationCommitIndeterminate),
        static_cast<int>(first.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationServiceMode::CommitIndeterminate),
        static_cast<int>(fixture.service.mode()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::RuntimeConfigurationReadStatus::
                             ConfigurationRuntimeUnavailable),
        static_cast<int>(fixture.service.acquireRuntime().status));
    fixture.store.clearFaults();
    const auto second = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(second.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::Operational),
        static_cast<int>(fixture.service.mode()));
}

void test_reset_root_unknown_is_resolved_new_on_later_call() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    fixture.store.faultWrite(
        "cr0", device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
        true, true);
    const auto first = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationCommitIndeterminate),
        static_cast<int>(first.status));
    fixture.store.clearFaults();
    const auto second = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(second.status));
    const auto proof = fixture.recovery->takeAuthorizedRunEpochHandoffProof();
    TEST_ASSERT_TRUE(proof.has_value());
    TEST_ASSERT_EQUAL_UINT64(1U, proof->previousEpoch().value());
    TEST_ASSERT_EQUAL_UINT64(2U, proof->currentEpoch().value());
    auto runtime = fixture.service.acquireRuntime();
    TEST_ASSERT_EQUAL_UINT64(2U, runtime.lease.get().storageEpoch().value());
}

void test_internal_runtime_failure_is_not_reset_eligible() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    fermentation::ConfigurationServiceTestAccess::setMode(
        fixture.service,
        fermentation::ConfigurationServiceMode::RuntimeFailure);
    const auto writes = fixture.store.writeCount();
    const auto reset = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::StateTransitionRejected),
        static_cast<int>(reset.status));
    TEST_ASSERT_EQUAL_UINT32(writes, fixture.store.writeCount());
}

void test_no_runtime_failure_exposes_exactly_one_safety_producer() {
    Fixture fixture;
    fixture.store.put("pc2", "corrupt");
    const auto result = fixture.recovery->boot();
    TEST_ASSERT_TRUE(result.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationSafetyProducer::
                             ConfigurationIntegrityFailure),
        static_cast<int>(*result.safetyProducer));
}

void test_recovery_reserves_model_budget_before_factory_allocation() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    auto preview = fixture.service.beginPreview();
    TEST_ASSERT_TRUE(preview.lease.valid());
    const auto models = fixture.service.fullModelGenerationCount();
    const auto writes = fixture.store.writeCount();
    const auto reset = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationModelBudgetBusy),
        static_cast<int>(reset.status));
    TEST_ASSERT_FALSE(reset.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_UINT32(models,
                             fixture.service.fullModelGenerationCount());
    TEST_ASSERT_EQUAL_UINT32(writes, fixture.store.writeCount());
}

void test_stale_root_resolution_binding_fails_closed() {
    Fixture fixture;
    fixture.store.faultWrite(
        "cr0", device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
        true, true);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationCommitIndeterminate),
        static_cast<int>(fixture.recovery->boot().status));
    fermentation::ConfigurationServiceTestAccess::setStateRevision(
        fixture.service, fixture.service.stateRevision() + 1U);
    fixture.store.clearFaults();
    const auto result = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationIntegrityFailure),
        static_cast<int>(result.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationServiceMode::RuntimeFailure),
        static_cast<int>(fixture.service.mode()));
}

void test_each_initialization_phase_resumes_after_definite_or_old_outcome() {
    const char* keys[]{"cb0", "uc0", "sc0", "pc0", "cm0", "cr0", "cb1"};
    struct Outcome {
        device_platform::StateStoreWriteStatus status;
        bool commit;
        std::optional<device_platform::StateStoreReadStatus> readbackFault;
    };
    const Outcome outcomes[]{
        {device_platform::StateStoreWriteStatus::WriteError, false,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CapacityError, false,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CommitOutcomeUnknown, false,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CommitOutcomeUnknown, true,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CommitOutcomeUnknown, true,
         device_platform::StateStoreReadStatus::ReadError},
        {device_platform::StateStoreWriteStatus::Success, true,
         device_platform::StateStoreReadStatus::ReadError},
        {device_platform::StateStoreWriteStatus::Success, true,
         device_platform::StateStoreReadStatus::CapacityError}};
    for (const auto* cutKey : keys) {
        for (const auto outcome : outcomes) {
            Fixture fixture;
            fixture.store.put("touch-calibration", "sentinel");
            if (outcome.readbackFault.has_value()) {
                fixture.store.faultWriteReadback(cutKey, outcome.status,
                                                 outcome.commit,
                                                 *outcome.readbackFault);
            } else {
                fixture.store.faultWrite(cutKey, outcome.status,
                                         outcome.commit);
            }
            const auto first = fixture.recovery->boot();
            if (outcome.status != device_platform::StateStoreWriteStatus::
                                      CommitOutcomeUnknown ||
                !outcome.commit || outcome.readbackFault.has_value()) {
                TEST_ASSERT_NOT_EQUAL(
                    static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                         FactoryInitializationCompleted),
                    static_cast<int>(first.status));
            }
            fixture.store.clearFaults();
            const auto resumed =
                first.status == fermentation::ConfigurationRecoveryStatus::
                                    FactoryInitializationCompleted
                    ? FreshBootResult{first.status, 1U}
                    : bootWithFreshServices(fixture.store, fixture.resolver);
            TEST_ASSERT_TRUE_MESSAGE(
                resumed.status == fermentation::ConfigurationRecoveryStatus::
                                      FactoryInitializationCompleted ||
                    resumed.status ==
                        fermentation::ConfigurationRecoveryStatus::RuntimeReady,
                cutKey);
            TEST_ASSERT_EQUAL_UINT64(1U, resumed.runtimeEpoch);
            TEST_ASSERT_EQUAL_STRING(
                "sentinel", fixture.store.value("touch-calibration")->c_str());
        }
    }
}

void test_each_reset_phase_resumes_after_definite_or_old_outcome() {
    const char* keys[]{"cb0", "uc0", "sc0", "pc0", "cm0", "cr0", "cb1"};
    struct Outcome {
        device_platform::StateStoreWriteStatus status;
        bool commit;
        std::optional<device_platform::StateStoreReadStatus> readbackFault;
    };
    const Outcome outcomes[]{
        {device_platform::StateStoreWriteStatus::WriteError, false,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CapacityError, false,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CommitOutcomeUnknown, false,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CommitOutcomeUnknown, true,
         std::nullopt},
        {device_platform::StateStoreWriteStatus::CommitOutcomeUnknown, true,
         device_platform::StateStoreReadStatus::ReadError},
        {device_platform::StateStoreWriteStatus::Success, true,
         device_platform::StateStoreReadStatus::ReadError},
        {device_platform::StateStoreWriteStatus::Success, true,
         device_platform::StateStoreReadStatus::CapacityError}};
    for (const auto* cutKey : keys) {
        for (const auto outcome : outcomes) {
            Fixture fixture;
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                     FactoryInitializationCompleted),
                static_cast<int>(fixture.recovery->boot().status));
            fixture.store.put("touch-calibration", "sentinel");
            if (outcome.readbackFault.has_value()) {
                fixture.store.faultWriteReadback(cutKey, outcome.status,
                                                 outcome.commit,
                                                 *outcome.readbackFault);
            } else {
                fixture.store.faultWrite(cutKey, outcome.status,
                                         outcome.commit);
            }
            const auto first = fixture.recovery->beginAuthorizedFactoryReset();
            if (outcome.status != device_platform::StateStoreWriteStatus::
                                      CommitOutcomeUnknown ||
                !outcome.commit || outcome.readbackFault.has_value()) {
                TEST_ASSERT_NOT_EQUAL(
                    static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                         FactoryResetCompleted),
                    static_cast<int>(first.status));
            }
            fixture.store.clearFaults();
            const auto resumed =
                first.status == fermentation::ConfigurationRecoveryStatus::
                                    FactoryResetCompleted
                    ? FreshBootResult{first.status, 2U}
                    : bootWithFreshServices(fixture.store, fixture.resolver,
                                            true);
            TEST_ASSERT_TRUE_MESSAGE(
                resumed.status == fermentation::ConfigurationRecoveryStatus::
                                      FactoryResetCompleted ||
                    resumed.status ==
                        fermentation::ConfigurationRecoveryStatus::RuntimeReady,
                cutKey);
            TEST_ASSERT_EQUAL_UINT64(2U, resumed.runtimeEpoch);
            TEST_ASSERT_EQUAL_STRING(
                "sentinel", fixture.store.value("touch-calibration")->c_str());
        }
    }
}

void test_schema1_epoch_overflow_blocks_before_graph_or_factory_model() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    const auto writesBefore = fixture.store.writeCount();
    const auto modelsBefore = fixture.service.fullModelGenerationCount();
    const auto epoch = std::numeric_limits<std::uint64_t>::max() / 2U;
    const auto bytes = legacyBootstrapBytes(
        epoch, epoch * 2U,
        fermentation::ConfigurationBootstrapState::Initialized);
    fixture.store.erase("cb1");
    fixture.store.put("cb0", bytes);
    const auto reads = fixture.store.readCount();
    const auto result = fixture.recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::CounterOverflow),
        static_cast<int>(result.status));
    TEST_ASSERT_FALSE(result.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::Operational),
        static_cast<int>(fixture.service.mode()));
    TEST_ASSERT_EQUAL_UINT32(reads + 2U, fixture.store.readCount());
    TEST_ASSERT_EQUAL_UINT32(writesBefore, fixture.store.writeCount());
    TEST_ASSERT_EQUAL_UINT32(modelsBefore,
                             fixture.service.fullModelGenerationCount());
}

void test_additive_unknown_records_and_envelope_versions_have_no_partial_effect() {
    for (std::size_t variant = 0U; variant < 2U; ++variant) {
        Fixture fixture;
        std::string bytes;
        if (variant == 0U) {
            TEST_ASSERT_TRUE(
                device_platform::encodeEnvelope(
                    {device_platform::RecordTypeId{65000U}, 1U,
                     device_platform::StorageEpoch{1U}, 1U, std::nullopt, "x"},
                    bytes,
                    128U) == device_platform::EnvelopeEncodeStatus::Success);
        } else {
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(
                    fermentation::ConfigurationBootstrapCodecStatus::Success),
                static_cast<
                    int>(fermentation::encodeConfigurationBootstrapRecord(
                    {fermentation::ConfigurationBootstrapSequence{1U},
                     fermentation::kConfigurationStorageFormatVersion1,
                     device_platform::StorageEpoch{1U},
                     fermentation::ConfigurationBootstrapState::Initializing},
                    bytes)));
            bytes[5] = 2;
        }
        fixture.store.put("cb0", bytes);
        const auto result = fixture.recovery->boot();
        TEST_ASSERT_TRUE(
            result.status == fermentation::ConfigurationRecoveryStatus::
                                 ConfigurationIntegrityFailure ||
            result.status == fermentation::ConfigurationRecoveryStatus::
                                 UnsupportedNewerConfigurationSchema ||
            result.status == fermentation::ConfigurationRecoveryStatus::
                                 ConfigurationUnavailable);
        if (result.status == fermentation::ConfigurationRecoveryStatus::
                                 UnsupportedNewerConfigurationSchema ||
            result.status == fermentation::ConfigurationRecoveryStatus::
                                 ConfigurationIntegrityFailure) {
            TEST_ASSERT_TRUE(result.safetyProducer.has_value());
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(fermentation::ConfigurationSafetyProducer::
                                     ConfigurationIntegrityFailure),
                static_cast<int>(*result.safetyProducer));
        }
        TEST_ASSERT_EQUAL_UINT32(0U, fixture.store.writeCount());
        TEST_ASSERT_EQUAL_UINT32(0U,
                                 fixture.service.fullModelGenerationCount());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::RuntimeConfigurationReadStatus::
                                 ConfigurationRuntimeUnavailable),
            static_cast<int>(fixture.service.acquireRuntime().status));
    }
}

// Success plus a readback that does not confirm the new bytes (missing, or
// still exactly the old content) is an integrity failure. The old runtime
// must never be handed out again afterwards: cancelRecovery() must not run.
void test_reset_write_integrity_failure_fails_closed_without_cancelling() {
    const bool eraseTargetFirst[]{true, false};
    for (const auto eraseTarget : eraseTargetFirst) {
        Fixture fixture;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(fixture.recovery->boot().status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::Operational),
            static_cast<int>(fixture.service.mode()));
        if (eraseTarget) {
            // Target slot cb0 has never been written before: the readback
            // after a falsely reported Success finds nothing at all.
            fixture.store.erase("cb0");
        }
        // write() reports Success but does not actually commit: the
        // readback still proves either no bytes or the old bytes, never
        // the new target record.
        fixture.store.faultWrite(
            "cb0", device_platform::StateStoreWriteStatus::Success, false);
        const auto writesBefore = fixture.store.writeCount();
        const auto result = fixture.recovery->beginAuthorizedFactoryReset();
        TEST_ASSERT_EQUAL_INT_MESSAGE(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 ConfigurationIntegrityFailure),
            static_cast<int>(result.status), eraseTarget ? "missing" : "old");
        TEST_ASSERT_TRUE(result.safetyProducer.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationSafetyProducer::
                                 ConfigurationIntegrityFailure),
            static_cast<int>(*result.safetyProducer));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::RuntimeFailure),
            static_cast<int>(fixture.service.mode()));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::RuntimeConfigurationReadStatus::
                                 ConfigurationRuntimeUnavailable),
            static_cast<int>(fixture.service.acquireRuntime().status));
        TEST_ASSERT_EQUAL_UINT32(writesBefore + 1U, fixture.store.writeCount());
    }
}

// A write attempt that is provably never applied (WriteError,
// write-CapacityError, or a CommitOutcomeUnknown readback confirming the
// old bytes) is safe: the old runtime may be handed out again and no
// safety producer applies.
void test_reset_write_safe_failures_cancel_back_to_old_runtime() {
    struct Case {
        device_platform::StateStoreWriteStatus status;
        bool commit;
    };
    const Case cases[]{
        {device_platform::StateStoreWriteStatus::WriteError, false},
        {device_platform::StateStoreWriteStatus::CapacityError, false},
        {device_platform::StateStoreWriteStatus::CommitOutcomeUnknown, false}};
    for (const auto& item : cases) {
        Fixture fixture;
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(fixture.recovery->boot().status));
        fixture.store.faultWrite("cb0", item.status, item.commit);
        const auto result = fixture.recovery->beginAuthorizedFactoryReset();
        TEST_ASSERT_FALSE(result.safetyProducer.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::Operational),
            static_cast<int>(fixture.service.mode()));
        auto runtime = fixture.service.acquireRuntime();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::RuntimeConfigurationReadStatus::
                                 RuntimeLeaseGranted),
            static_cast<int>(runtime.status));
        TEST_ASSERT_EQUAL_UINT64(1U,
                                 runtime.lease.get().storageEpoch().value());
        fixture.store.clearFaults();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryResetCompleted),
            static_cast<int>(
                fixture.recovery->beginAuthorizedFactoryReset().status));
    }
}

// The same safe-failure classification without any prior runtime: the
// service must still cancel back to NoRuntime (not stay stuck) and the
// result must carry a producer, since no runtime is available to a caller.
void test_reset_write_safe_failure_without_runtime_gets_producer() {
    LocalStore store;
    Resolver resolver;
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(recovery->boot().status));
    }
    eraseConfigurationGraphRecords(store);
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(store);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    auto recovery = fermentation::ConfigurationRecoveryService::create(
        store, bootstrap, graph, service, coordinator);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationUnavailable),
        static_cast<int>(recovery->boot().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationServiceMode::ResetEligibleNoRuntime),
        static_cast<int>(service.mode()));
    store.faultWrite("cb0", device_platform::StateStoreWriteStatus::WriteError,
                     false);
    const auto result = recovery->beginAuthorizedFactoryReset();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::PersistenceWriteFailure),
        static_cast<int>(result.status));
    TEST_ASSERT_TRUE(result.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationSafetyProducer::
                             ConfigurationUnavailable),
        static_cast<int>(*result.safetyProducer));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::NoRuntime),
        static_cast<int>(service.mode()));
}

// A mode latched by an earlier boot() (ResetEligibleNoRuntime) must never be
// trusted as-is: every beginAuthorizedFactoryReset() call re-derives
// eligibility from the current persisted state under the freshly acquired
// lease. Conditions that appear only after the earlier classification must
// still block the reset without any write.
void test_reset_eligibility_is_reproven_on_every_call() {
    struct Blocker {
        const char* name;
        void (*apply)(LocalStore&);
    };
    const Blocker blockers[]{
        {"root-read-error",
         [](LocalStore& store) {
             store.faultRead("cr0",
                             device_platform::StateStoreReadStatus::ReadError);
         }},
        {"root-capacity-error",
         [](LocalStore& store) {
             store.faultRead(
                 "cr0", device_platform::StateStoreReadStatus::CapacityError);
         }},
        {"root-unsupported-newer-schema", [](LocalStore& store) {
             std::string bytes;
             TEST_ASSERT_TRUE(
                 device_platform::encodeEnvelope(
                     {fermentation::configuration_storage_contract::
                          kConfigurationRootRecordType,
                      fermentation::kConfigurationRootSchemaVersion1 + 1U,
                      device_platform::StorageEpoch{1U}, 1U, std::nullopt,
                      std::string(5U, '\0')},
                     bytes,
                     128U) == device_platform::EnvelopeEncodeStatus::Success);
             store.put("cr0", bytes);
         }}};
    for (const auto& blocker : blockers) {
        LocalStore store;
        Resolver resolver;
        {
            fermentation::ConfigurationMutationCoordinator coordinator;
            fermentation::ConfigurationBootstrapStore bootstrap(store);
            fermentation::ConfigurationGraphStore graph(store, resolver);
            fermentation::ConfigurationService service(coordinator, graph,
                                                       resolver);
            auto recovery = fermentation::ConfigurationRecoveryService::create(
                store, bootstrap, graph, service, coordinator);
            TEST_ASSERT_EQUAL_INT(
                static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                     FactoryInitializationCompleted),
                static_cast<int>(recovery->boot().status));
        }
        eraseConfigurationGraphRecords(store);
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT_MESSAGE(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 ConfigurationUnavailable),
            static_cast<int>(recovery->boot().status), blocker.name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::ResetEligibleNoRuntime),
            static_cast<int>(service.mode()), blocker.name);

        blocker.apply(store);
        const auto writesBefore = store.writeCount();
        const auto blocked = recovery->beginAuthorizedFactoryReset();
        TEST_ASSERT_NOT_EQUAL_MESSAGE(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryResetCompleted),
            static_cast<int>(blocked.status), blocker.name);
        TEST_ASSERT_EQUAL_UINT32_MESSAGE(writesBefore, store.writeCount(),
                                         blocker.name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::ResetEligibleNoRuntime),
            static_cast<int>(service.mode()), blocker.name);
    }
}

// The unchanged case: eligibility re-derived from the same still-missing
// graph must still succeed and actually write Resetting.
void test_reset_eligibility_reproof_still_succeeds_when_unchanged() {
    LocalStore store;
    Resolver resolver;
    {
        fermentation::ConfigurationMutationCoordinator coordinator;
        fermentation::ConfigurationBootstrapStore bootstrap(store);
        fermentation::ConfigurationGraphStore graph(store, resolver);
        fermentation::ConfigurationService service(coordinator, graph,
                                                   resolver);
        auto recovery = fermentation::ConfigurationRecoveryService::create(
            store, bootstrap, graph, service, coordinator);
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 FactoryInitializationCompleted),
            static_cast<int>(recovery->boot().status));
    }
    eraseConfigurationGraphRecords(store);
    fermentation::ConfigurationMutationCoordinator coordinator;
    fermentation::ConfigurationBootstrapStore bootstrap(store);
    fermentation::ConfigurationGraphStore graph(store, resolver);
    fermentation::ConfigurationService service(coordinator, graph, resolver);
    auto recovery = fermentation::ConfigurationRecoveryService::create(
        store, bootstrap, graph, service, coordinator);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationUnavailable),
        static_cast<int>(recovery->boot().status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationServiceMode::ResetEligibleNoRuntime),
        static_cast<int>(service.mode()));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(recovery->beginAuthorizedFactoryReset().status));
    auto runtime = service.acquireRuntime();
    TEST_ASSERT_EQUAL_UINT64(2U, runtime.lease.get().storageEpoch().value());
}

// A real BootstrapFinalizationPending state: publish an initial graph, then
// have the bootstrap's own Initializing->Initialized write fail so the
// service is left with a published graph but an unconfirmed bootstrap.
void reachBootstrapFinalizationPendingViaFailedCb1Write(Fixture& fixture) {
    fixture.store.faultWrite(
        "cb1", device_platform::StateStoreWriteStatus::WriteError, false);
    const auto first = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::PersistenceWriteFailure),
        static_cast<int>(first.status));
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::
                             BootstrapFinalizationPending),
        static_cast<int>(fixture.service.mode()));
    fixture.store.clearFaults();
}

// classifyBootstrapFinalization() is shared by the direct publish path and
// the BootstrapFinalizationPending resume path in boot(): this table drives
// the resume path through every reachable ConfigurationBootstrapWriteStatus
// outcome for the pending Initializing->Initialized write and checks status,
// producer, mode and runtime availability for each.
void test_bootstrap_finalization_resume_matches_outcome_matrix() {
    struct Case {
        const char* name;
        void (*injectFault)(LocalStore&);
        fermentation::ConfigurationRecoveryStatus expectedStatus;
        std::optional<fermentation::ConfigurationSafetyProducer>
            expectedProducer;
        fermentation::ConfigurationServiceMode expectedMode;
    };
    const Case cases[]{
        {"write-error",
         [](LocalStore& store) {
             store.faultWrite(
                 "cb1", device_platform::StateStoreWriteStatus::WriteError,
                 false);
         },
         fermentation::ConfigurationRecoveryStatus::PersistenceWriteFailure,
         fermentation::ConfigurationSafetyProducer::ConfigurationUnavailable,
         fermentation::ConfigurationServiceMode::BootstrapFinalizationPending},
        {"write-capacity-error",
         [](LocalStore& store) {
             store.faultWrite(
                 "cb1", device_platform::StateStoreWriteStatus::CapacityError,
                 false);
         },
         fermentation::ConfigurationRecoveryStatus::PersistenceCapacityFailure,
         fermentation::ConfigurationSafetyProducer::ConfigurationUnavailable,
         fermentation::ConfigurationServiceMode::BootstrapFinalizationPending},
        {"commit-not-effective",
         [](LocalStore& store) {
             store.faultWrite(
                 "cb1",
                 device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
                 false);
         },
         fermentation::ConfigurationRecoveryStatus::PersistenceWriteFailure,
         fermentation::ConfigurationSafetyProducer::ConfigurationUnavailable,
         fermentation::ConfigurationServiceMode::BootstrapFinalizationPending},
        {"commit-indeterminate",
         [](LocalStore& store) {
             store.faultWriteReadback(
                 "cb1",
                 device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
                 true, device_platform::StateStoreReadStatus::ReadError);
         },
         fermentation::ConfigurationRecoveryStatus::
             BootstrapCommitIndeterminate,
         fermentation::ConfigurationSafetyProducer::ConfigurationUnavailable,
         fermentation::ConfigurationServiceMode::BootstrapFinalizationPending},
        {"integrity-failure-success-with-old-readback",
         [](LocalStore& store) {
             store.faultWrite(
                 "cb1", device_platform::StateStoreWriteStatus::Success, false);
         },
         fermentation::ConfigurationRecoveryStatus::
             ConfigurationIntegrityFailure,
         fermentation::ConfigurationSafetyProducer::
             ConfigurationIntegrityFailure,
         fermentation::ConfigurationServiceMode::RuntimeFailure},
        {"prior-read-read-error",
         [](LocalStore& store) {
             store.faultReadAfterOccurrences(
                 "cb1", device_platform::StateStoreReadStatus::ReadError, 2U);
         },
         fermentation::ConfigurationRecoveryStatus::PersistenceReadFailure,
         fermentation::ConfigurationSafetyProducer::ConfigurationUnavailable,
         fermentation::ConfigurationServiceMode::BootstrapFinalizationPending},
        {"prior-read-capacity-error",
         [](LocalStore& store) {
             store.faultReadAfterOccurrences(
                 "cb1", device_platform::StateStoreReadStatus::CapacityError,
                 2U);
         },
         fermentation::ConfigurationRecoveryStatus::PersistenceCapacityFailure,
         fermentation::ConfigurationSafetyProducer::ConfigurationUnavailable,
         fermentation::ConfigurationServiceMode::BootstrapFinalizationPending},
    };
    for (const auto& item : cases) {
        Fixture fixture;
        reachBootstrapFinalizationPendingViaFailedCb1Write(fixture);
        item.injectFault(fixture.store);
        const auto writesBefore = fixture.store.writeCount();
        const auto resumed = fixture.recovery->boot();
        TEST_ASSERT_EQUAL_INT_MESSAGE(static_cast<int>(item.expectedStatus),
                                      static_cast<int>(resumed.status),
                                      item.name);
        TEST_ASSERT_EQUAL_MESSAGE(item.expectedProducer.has_value(),
                                  resumed.safetyProducer.has_value(),
                                  item.name);
        if (item.expectedProducer.has_value()) {
            TEST_ASSERT_EQUAL_INT_MESSAGE(
                static_cast<int>(*item.expectedProducer),
                static_cast<int>(*resumed.safetyProducer), item.name);
        }
        TEST_ASSERT_EQUAL_INT_MESSAGE(static_cast<int>(item.expectedMode),
                                      static_cast<int>(fixture.service.mode()),
                                      item.name);
        TEST_ASSERT_EQUAL_INT_MESSAGE(
            static_cast<int>(fermentation::RuntimeConfigurationReadStatus::
                                 ConfigurationRuntimeUnavailable),
            static_cast<int>(fixture.service.acquireRuntime().status),
            item.name);
        // At most the single attempted cb1 write happens; a prior-read
        // fault blocks before any write is attempted at all.
        TEST_ASSERT_LESS_OR_EQUAL_UINT32_MESSAGE(
            writesBefore + 1U, fixture.store.writeCount(), item.name);
    }
}

// The success case on resume must behave exactly like the direct-publish
// success path: finalize, become Operational and grant a normal runtime
// lease.
void test_bootstrap_finalization_resume_success_matches_direct_path() {
    Fixture fixture;
    reachBootstrapFinalizationPendingViaFailedCb1Write(fixture);
    const auto resumed = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(resumed.status));
    TEST_ASSERT_FALSE(resumed.safetyProducer.has_value());
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationServiceMode::Operational),
        static_cast<int>(fixture.service.mode()));
    auto runtime = fixture.service.acquireRuntime();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::RuntimeConfigurationReadStatus::RuntimeLeaseGranted),
        static_cast<int>(runtime.status));
    TEST_ASSERT_EQUAL_UINT64(1U, runtime.lease.get().storageEpoch().value());
}

// writeSuccessor()'s CounterOverflow guard for this specific call
// (Initializing/Resetting -> Initialized) checks
// `expected.record.sequence.value() == UINT64_MAX`. That is provably
// unreachable here: isPlausible() requires `2 * storageEpoch` to fit in a
// uint64_t and, for Resetting, `sequence == 2 * storageEpoch - 1`, so the
// largest sequence any Initializing/Resetting record can ever decode with is
// UINT64_MAX - 2 (at the largest representable epoch). A record that could
// trigger this guard could never have passed isPlausible() on decode in the
// first place, so it can never reach boot() as `expected` to begin with.
// classifyBootstrapFinalization() still maps CounterOverflow correctly by
// construction (bootstrapFailureLeavesOldState() includes it, exactly like
// the reachable WriteError/CapacityError/CommitNotEffective cases already
// covered above), so no dedicated reachability test exists for it here; the
// epoch-overflow guard for Resetting itself is exercised by
// test_schema1_epoch_overflow_blocks_before_graph_or_factory_model.

// Regression: introducing the shared classifyBootstrapFinalization() helper
// must not change finalizePublishedGraph()'s own direct-path outcomes.
void test_direct_bootstrap_finalization_outcomes_are_unchanged() {
    {
        Fixture fixture;
        fixture.store.faultWrite(
            "cb1", device_platform::StateStoreWriteStatus::WriteError, false);
        const auto result = fixture.recovery->boot();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 PersistenceWriteFailure),
            static_cast<int>(result.status));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationServiceMode::
                                 BootstrapFinalizationPending),
            static_cast<int>(fixture.service.mode()));
    }
    {
        Fixture fixture;
        fixture.store.faultWrite(
            "cb1", device_platform::StateStoreWriteStatus::Success, false);
        const auto result = fixture.recovery->boot();
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                                 ConfigurationIntegrityFailure),
            static_cast<int>(result.status));
        TEST_ASSERT_TRUE(result.safetyProducer.has_value());
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(fermentation::ConfigurationSafetyProducer::
                                 ConfigurationIntegrityFailure),
            static_cast<int>(*result.safetyProducer));
        TEST_ASSERT_EQUAL_INT(
            static_cast<int>(
                fermentation::ConfigurationServiceMode::RuntimeFailure),
            static_cast<int>(fixture.service.mode()));
    }
}

// Upper bounds every peak field is checked against: derived from the fixed
// document/manifest/root/bootstrap envelope limits, never from an observed
// value, so a regression that quietly grows a peak is caught.
constexpr std::size_t kMaxDocumentEnvelopeCapacity =
    fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes +
    45U;
constexpr std::size_t kMaxSmallCanonicalRecordCapacity =
    fermentation::configuration_limits::
        kMaximumConfigurationManifestEnvelopeBytes +
    fermentation::configuration_limits::kMaximumConfigurationRootEnvelopeBytes +
    fermentation::configuration_limits::
        kMaximumConfigurationBootstrapEnvelopeBytes;

void test_recovery_resource_peaks_are_measured_and_bounded() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    const auto peaks = fixture.recovery->lastResourcePeaks();
    TEST_ASSERT_TRUE(peaks.has_value());
    TEST_ASSERT_GREATER_THAN(0U, peaks->programPayloadCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes,
        peaks->programPayloadCapacity);
    TEST_ASSERT_GREATER_THAN(0U, peaks->documentEnvelopeCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaxDocumentEnvelopeCapacity,
                                     peaks->documentEnvelopeCapacity);
    TEST_ASSERT_GREATER_THAN(0U, peaks->storeReadbackCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaxDocumentEnvelopeCapacity,
                                     peaks->storeReadbackCapacity);
    TEST_ASSERT_GREATER_THAN(0U, peaks->smallCanonicalRecordCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaxSmallCanonicalRecordCapacity,
                                     peaks->smallCanonicalRecordCapacity);
    TEST_ASSERT_EQUAL_UINT32(0U, peaks->indeterminateContextCapacity);
    // The exactly-empty-store factory-novelty proof skips slot scanning
    // entirely (see the exact-19-reads contract): no slot-scan buffer is
    // read at all for the very first factory initialization.
    TEST_ASSERT_EQUAL_UINT32(0U, peaks->slotScanReadCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(
        fermentation::configuration_limits::
            kMaxDistinctConfigurationModelGenerations,
        peaks->fullModelGenerations);
    std::printf(
        "ISSUE57_INIT_RESOURCE_PEAK payload=%zu envelope=%zu readback=%zu "
        "small=%zu scan=%zu indeterminate=%zu models=%zu\n",
        peaks->programPayloadCapacity, peaks->documentEnvelopeCapacity,
        peaks->storeReadbackCapacity, peaks->smallCanonicalRecordCapacity,
        peaks->slotScanReadCapacity, peaks->indeterminateContextCapacity,
        peaks->fullModelGenerations);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(
            fixture.recovery->beginAuthorizedFactoryReset().status));
    const auto resetPeaks = fixture.recovery->lastResourcePeaks();
    TEST_ASSERT_TRUE(resetPeaks.has_value());
    // The reset scans the small factory-sized epoch-1 leftovers written by
    // the preceding initialization: bounded, but no longer zero, since a
    // real reset is never provably empty and must always scan.
    TEST_ASSERT_GREATER_THAN(0U, resetPeaks->slotScanReadCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaxDocumentEnvelopeCapacity,
                                     resetPeaks->slotScanReadCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(
        fermentation::configuration_limits::
            kMaxDistinctConfigurationModelGenerations,
        resetPeaks->fullModelGenerations);
    std::printf(
        "ISSUE57_RESET_RESOURCE_PEAK payload=%zu envelope=%zu readback=%zu "
        "small=%zu scan=%zu indeterminate=%zu models=%zu\n",
        resetPeaks->programPayloadCapacity,
        resetPeaks->documentEnvelopeCapacity, resetPeaks->storeReadbackCapacity,
        resetPeaks->smallCanonicalRecordCapacity,
        resetPeaks->slotScanReadCapacity,
        resetPeaks->indeterminateContextCapacity,
        resetPeaks->fullModelGenerations);

    Fixture indeterminateFixture;
    indeterminateFixture.store.faultWrite(
        "cr0", device_platform::StateStoreWriteStatus::CommitOutcomeUnknown,
        true, true);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             ConfigurationCommitIndeterminate),
        static_cast<int>(indeterminateFixture.recovery->boot().status));
    const auto indeterminatePeaks =
        indeterminateFixture.recovery->lastResourcePeaks();
    TEST_ASSERT_TRUE(indeterminatePeaks.has_value());
    TEST_ASSERT_GREATER_THAN(0U,
                             indeterminatePeaks->indeterminateContextCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(
        kMaxSmallCanonicalRecordCapacity * 2U,
        indeterminatePeaks->indeterminateContextCapacity);
    std::printf(
        "ISSUE57_INDETERMINATE_RESOURCE_PEAK small=%zu context=%zu "
        "models=%zu\n",
        indeterminatePeaks->smallCanonicalRecordCapacity,
        indeterminatePeaks->indeterminateContextCapacity,
        indeterminatePeaks->fullModelGenerations);
}

// The worst realistic slot-scan case: a full-size leftover ProgramCatalog
// envelope from the previous epoch is read in full while scanning for a
// safe target slot during a reset, even though only its small descriptor is
// kept afterwards (see PreparedInitialConfigurationGraph::
// previousTargetProgramRecord). The resource report must show that
// transient 32805-byte buffer, not just the small kept descriptor or the
// small new write-back readback.
void test_recovery_resource_peaks_show_maximal_old_program_catalog_scan() {
    Fixture fixture;
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(fixture.recovery->boot().status));
    const std::string maximumPayload(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes,
        'x');
    std::string maximumEnvelope;
    TEST_ASSERT_TRUE(device_platform::encodeEnvelope(
                         {fermentation::configuration_storage_contract::
                              kProgramCatalogRecordType,
                          1U, device_platform::StorageEpoch{1U}, 1U,
                          std::nullopt, maximumPayload},
                         maximumEnvelope,
                         fermentation::configuration_limits::
                                 kMaximumProgramCatalogPayloadBytes +
                             45U) ==
                     device_platform::EnvelopeEncodeStatus::Success);
    fixture.store.put("pc0", maximumEnvelope);
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(
            fermentation::ConfigurationRecoveryStatus::FactoryResetCompleted),
        static_cast<int>(
            fixture.recovery->beginAuthorizedFactoryReset().status));
    const auto peaks = fixture.recovery->lastResourcePeaks();
    TEST_ASSERT_TRUE(peaks.has_value());
    TEST_ASSERT_GREATER_OR_EQUAL_UINT32(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes +
            37U,
        peaks->slotScanReadCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaxDocumentEnvelopeCapacity,
                                     peaks->slotScanReadCapacity);
    // Only a small descriptor of the old leftover record survives into the
    // new record's own envelope/readback peaks.
    TEST_ASSERT_LESS_THAN_UINT32(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes,
        peaks->documentEnvelopeCapacity);
    TEST_ASSERT_LESS_THAN_UINT32(
        fermentation::configuration_limits::kMaximumProgramCatalogPayloadBytes,
        peaks->storeReadbackCapacity);
    std::printf(
        "ISSUE57_RESET_MAX_OLD_CATALOG_SCAN_PEAK scan=%zu envelope=%zu "
        "readback=%zu\n",
        peaks->slotScanReadCapacity, peaks->documentEnvelopeCapacity,
        peaks->storeReadbackCapacity);
}

// Resuming after an interrupted root write (cr0) re-derives the slot plan
// the same way a fresh reset does, this time re-scanning the already
// committed user/service/program/manifest records from before the
// interruption: the resume path must show a bounded, non-zero slot-scan
// peak from those real matched records, not a stale or missing value from
// before the interruption, and must not silently fall back to the
// empty-store fast path.
void test_recovery_resource_peaks_are_bounded_on_resume() {
    Fixture fixture;
    fixture.store.faultWrite(
        "cr0", device_platform::StateStoreWriteStatus::WriteError, false);
    const auto interrupted = fixture.recovery->boot();
    TEST_ASSERT_NOT_EQUAL(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(interrupted.status));
    fixture.store.clearFaults();
    const auto resumed = fixture.recovery->boot();
    TEST_ASSERT_EQUAL_INT(
        static_cast<int>(fermentation::ConfigurationRecoveryStatus::
                             FactoryInitializationCompleted),
        static_cast<int>(resumed.status));
    const auto peaks = fixture.recovery->lastResourcePeaks();
    TEST_ASSERT_TRUE(peaks.has_value());
    TEST_ASSERT_GREATER_THAN(0U, peaks->slotScanReadCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(kMaxDocumentEnvelopeCapacity,
                                     peaks->slotScanReadCapacity);
    TEST_ASSERT_LESS_OR_EQUAL_UINT32(
        fermentation::configuration_limits::
            kMaxDistinctConfigurationModelGenerations,
        peaks->fullModelGenerations);
}

}  // namespace

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_factory_boot_uses_exactly_one_factory_read_per_known_key);
    RUN_TEST(test_existing_bytes_without_bootstrap_are_not_factory_initialized);
    RUN_TEST(test_rootless_same_epoch_generation_is_integrity_failure);
    RUN_TEST(test_reboot_loads_initialized_graph);
    RUN_TEST(
        test_authentication_bootstrap_migrates_schema2_once_and_binds_root);
    RUN_TEST(
        test_authentication_handoff_waits_for_run_reset_and_rebinds_new_epoch);
    RUN_TEST(
        test_authorized_reset_recovers_indeterminate_handoff_and_corrupt_auth);
    RUN_TEST(test_synthetic_factory_fixture_survives_boot_and_authorized_reset);
    RUN_TEST(test_factory_reset_advances_epoch_and_preserves_touch_key);
    RUN_TEST(test_factory_reset_preserves_real_touch_calibration_record);
    RUN_TEST(
        test_reset_prepare_failure_keeps_operational_runtime_without_producer);
    RUN_TEST(test_root_unknown_new_is_resolved_without_publishing_early);
    RUN_TEST(test_factory_boot_read_error_is_fail_closed);
    RUN_TEST(test_initialization_resumes_after_each_definite_write_cut);
    RUN_TEST(test_root_unknown_old_requires_bound_resolution_before_retry);
    RUN_TEST(test_authorized_reset_without_runtime_recovers_missing_graph);
    RUN_TEST(test_consumed_handoff_is_not_reauthorized_after_reboot);
    RUN_TEST(test_split_store_and_coordinator_composition_is_rejected);
    RUN_TEST(test_reset_resumes_after_each_definite_write_cut);
    RUN_TEST(
        test_reset_keeps_retired_runtime_generation_until_last_reader_releases);
    RUN_TEST(test_state_revision_headroom_blocks_before_factory_write);
    RUN_TEST(test_shared_mutation_lease_blocks_boot_and_reset_without_writes);
    RUN_TEST(test_no_runtime_reset_busy_carries_producer);
    RUN_TEST(
        test_authorized_reset_recovers_corrupt_old_graph_without_reusing_slot);
    RUN_TEST(test_initialization_root_unknown_is_resolved_new_on_later_call);
    RUN_TEST(test_reset_root_unknown_is_resolved_new_on_later_call);
    RUN_TEST(test_internal_runtime_failure_is_not_reset_eligible);
    RUN_TEST(test_no_runtime_failure_exposes_exactly_one_safety_producer);
    RUN_TEST(test_recovery_reserves_model_budget_before_factory_allocation);
    RUN_TEST(test_stale_root_resolution_binding_fails_closed);
    RUN_TEST(
        test_each_initialization_phase_resumes_after_definite_or_old_outcome);
    RUN_TEST(test_each_reset_phase_resumes_after_definite_or_old_outcome);
    RUN_TEST(test_schema1_epoch_overflow_blocks_before_graph_or_factory_model);
    RUN_TEST(
        test_additive_unknown_records_and_envelope_versions_have_no_partial_effect);
    RUN_TEST(
        test_reset_write_integrity_failure_fails_closed_without_cancelling);
    RUN_TEST(test_reset_write_safe_failures_cancel_back_to_old_runtime);
    RUN_TEST(test_reset_write_safe_failure_without_runtime_gets_producer);
    RUN_TEST(test_reset_eligibility_is_reproven_on_every_call);
    RUN_TEST(test_reset_eligibility_reproof_still_succeeds_when_unchanged);
    RUN_TEST(test_bootstrap_finalization_resume_matches_outcome_matrix);
    RUN_TEST(test_bootstrap_finalization_resume_success_matches_direct_path);
    RUN_TEST(test_direct_bootstrap_finalization_outcomes_are_unchanged);
    RUN_TEST(test_recovery_resource_peaks_are_measured_and_bounded);
    RUN_TEST(
        test_recovery_resource_peaks_show_maximal_old_program_catalog_scan);
    RUN_TEST(test_recovery_resource_peaks_are_bounded_on_resume);
    return UNITY_END();
}
