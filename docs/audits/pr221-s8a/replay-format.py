from pathlib import Path
import subprocess

repo = Path.cwd()
file = 'main/fermentation_ui_renderer.cpp'
legacy = subprocess.check_output(['git','show',f'42819f9:{file}'], text=True)
current = (repo / file).read_text()
a = legacy[legacy.index('std::string celsiusText('):legacy.index('constexpr FermentationTemperatureRole kDiagnosticRoles')]
b = current[current.index('using TemperatureText ='):current.index('std::size_t visibleRowCount(')]
stub = '''
#include <algorithm>
#include <array>
#include <cassert>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <optional>
#include <string>
struct TemperatureView { std::optional<double> valueCelsius; };
'''
cases = '''
int main() {
    auto verifyDiag = [](std::optional<double> value) {
        assert(previous::diagnosticValueText(value) == revised::diagnosticValueText(value).data());
    };
    std::size_t count = 0;
    for (int i = -160000; i <= 160000; ++i) {
        const auto value = static_cast<double>(i) / 1000.0;
        verifyDiag(value);
        assert(previous::celsiusText(value) == revised::celsiusText(value));
        ++count;
    }
    for (const auto threshold : {-999.5, -999.0, -998.5, -129.5, -128.5, -99.95,
                                 -99.949, -0.05, -0.0, 0.05, 99.949, 99.95,
                                 128.5, 129.5, 998.5, 999.0, 999.5}) {
        for (const auto value : {threshold, std::nextafter(threshold, 10000),
                                  std::nextafter(threshold, -10000)}) {
            verifyDiag(value);
            ++count;
        }
    }
    verifyDiag(std::numeric_limits<double>::infinity());
    verifyDiag(-std::numeric_limits<double>::infinity());
    verifyDiag(std::numeric_limits<double>::quiet_NaN());
    verifyDiag(std::nullopt);
    assert(previous::celsiusText(std::nullopt) == revised::celsiusText(std::nullopt));
    for (const auto age : {0ULL, 999ULL, 1000ULL, 1999ULL, 2000ULL,
                            static_cast<unsigned long long>(std::numeric_limits<std::uint64_t>::max())}) {
        assert(previous::diagnosticAgeText(age) == revised::diagnosticAgeText(age).data());
    }
    assert(previous::diagnosticAgeText(std::nullopt) == revised::diagnosticAgeText(std::nullopt).data());
    std::printf("PASS: shared formatting matches original numerics across %zu values plus missing, non-finite and age boundaries\\n", count);
}
'''
p = Path('/tmp/pr221-lvgl-headless/format.cpp')
p.write_text(stub + 'namespace previous {\n' + a + '}\nnamespace revised {\n' + b + '}\n' + cases)
executable = p.with_suffix('')
subprocess.run(['g++','-std=c++17','-O2',str(p),'-o',str(executable)], check=True)
subprocess.run([str(executable)], check=True)
