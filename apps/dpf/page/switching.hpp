// SPDX-License-Identifier: GPL-3.0-only
// the xDrive switch of the welcome page, and the reader its requests need
#ifndef APPS_DPF_PAGE_SWITCHING_HPP
#define APPS_DPF_PAGE_SWITCHING_HPP
#include "apps/dpf/home.h"
#include "apps/dpf/page/alerts.hpp"
#include "apps/dpf/page/uninstall.hpp"
#include "apps/dpf/page/xdrive.hpp"

namespace sport_page {
class DpfSwitch : public DpfAlerts {
public:
    const Message* uninstalling(bool marked) const {
        return &dpf_page::uninstall_message(language_, marked, xdrive_.pill() != dpf_page::pill_none);
    }
    // a request is served by a reader started for it
    const char* relaunch() {
        const bool start = start_;
        start_ = false;
        return start ? DPF_PROGRAM : 0;
    }

protected:
    DpfSwitch() : xdrive_(dpf_page::load_word(DPF_XDRIVE, "1")), start_(false) {}
    ~DpfSwitch() {}
    void switching(uint64_t ms, bool welcome) { start_ = xdrive_.step(ms, welcome) || start_; }
    dpf_page::XDrive xdrive_;

private:
    bool start_;
};
}
#endif
