// Copyright (c) 2026 Wavelet Lab
// SPDX-License-Identifier: MIT

#include "../usdr_soapy.h"
#include <usdr_logging.h>

#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <string>

#define CHECK_EQ(actual, expected)                                                      \
    do {                                                                                \
        const auto _a = (actual);                                                       \
        const auto _e = (expected);                                                     \
        if (!(_a == _e)) {                                                              \
            std::cerr << __FILE__ << ":" << __LINE__ << ": expected `" << _e            \
                      << "`, got `" << _a << "`\n";                                     \
            std::exit(1);                                                               \
        }                                                                               \
    } while (0)

static void test_device_string_formatting()
{
    CHECK_EQ(usdrSoapyDeviceString(SoapySDR::Kwargs{}), std::string(""));

    CHECK_EQ(
        usdrSoapyDeviceString(SoapySDR::Kwargs{
            {"bus", "pci"},
        }),
        std::string("bus=pci")
    );

    // Regression: KwargsToString joined with ", ", leaving a leading space in " device".
    CHECK_EQ(
        usdrSoapyDeviceString(SoapySDR::Kwargs{
            {"bus", "pci"},
            {"device", "usdr1"},
        }),
        std::string("bus=pci,device=usdr1")
    );

    // Non-device Soapy args must be excluded; device args emitted in sorted order.
    CHECK_EQ(
        usdrSoapyDeviceString(SoapySDR::Kwargs{
            {"driver", "usdr"},
            {"loglevel", "3"},
            {"rx12bit", "1"},
            {"bus", "pci"},
            {"device", "usdr2"},
            {"fe", "xmass"},
            {"extclk", "1"},
            {"extref", "0"},
        }),
        std::string("bus=pci,device=usdr2,extclk=1,extref=0,fe=xmass")
    );

    // Explicit device args override packed "dev" entries, and spaces in "dev" are normalized.
    CHECK_EQ(
        usdrSoapyDeviceString(SoapySDR::Kwargs{
            {"dev", "bus=pci, device=usdr0"},
            {"device", "usdr3"},
        }),
        std::string("bus=pci,device=usdr3")
    );

    // Flag-style parameters with empty values omit trailing '='.
    CHECK_EQ(
        usdrSoapyDeviceString(SoapySDR::Kwargs{
            {"dev", "bus=pci,nodec"},
        }),
        std::string("bus=pci,nodec")
    );
}

static void test_dmd_parse_whitespace()
{
    const unsigned orig_level = usdrlog_getlevel(NULL);
    pdm_dev_t dev = NULL;

    usdrlog_setlevel(NULL, USDR_LOG_INFO);
    int res = usdr_dmd_create_string("bus=none, loglevel=1", &dev);
    CHECK_EQ(res, -ENODEV);
    CHECK_EQ(usdrlog_getlevel(NULL), (unsigned)USDR_LOG_CRITICAL_WARNING);

    res = usdr_dmd_create_string(" , bus = none , loglevel = 2 ", &dev);
    CHECK_EQ(res, -ENODEV);
    CHECK_EQ(usdrlog_getlevel(NULL), (unsigned)USDR_LOG_WARNING);

    usdrlog_setlevel(NULL, orig_level);
}

int main()
{
    test_device_string_formatting();
    test_dmd_parse_whitespace();
    std::cout << "test_usdr_soapy_args: OK\n";
    return 0;
}
