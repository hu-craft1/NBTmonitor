// SPDX-License-Identifier: GPL-3.0-only
// HMI owns the page and the sidebar throughout the display session
#ifndef PLATFORM_SPORT_PAGE_PAGE_HPP
#define PLATFORM_SPORT_PAGE_PAGE_HPP
#include "platform/sport-page/poll.hpp"
#include "platform/sport-page/program.hpp"
#include "platform/sport-page/session.hpp"
#include "platform/sport-page/screen.hpp"
#include "platform/sport-page/watching.hpp"
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/keep_alive.hpp"
#include "platform/idrive/wakeup.hpp"
#include "platform/idrive/notice.hpp"

namespace sport_page {
class Page : public bmw::PluginApp {
public:
    Page(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&, Screen&);
    void schedule();
    void close();

private:
    friend class Watching;
    class Task : public bmw::Runnable {
    public:
        typedef void (Page::*Work)();
        Task(Page& page, Work work) : page_(page), work_(work) {}
        void run() { (page_.*work_)(); }
    private:
        Page& page_;
        Work work_;
    };
    enum { builtins = 4, capacity = builtins + max_feeds };
    enum { title_model = 4, flag_action = 21, max_pages = 8 };
    struct Subscription {
        Page* page;
        unsigned index;
        Feed feed;
        Poll poll;
        uint64_t received_ms, heard_ms;
        bool logged, silent;
    };
    static bool focus(void*, const bmw::Parcel&);
    static bool refresh(void*, const bmw::Parcel&);
    template<unsigned page> static bool choose(void* object, const bmw::Parcel&) {
        return press(*static_cast<Page*>(object), page);
    }
    static bool press(Page&, unsigned page);
    template<unsigned menu, unsigned i> static bool option(void* object, const bmw::Parcel&) {
        return static_cast<Page*>(object)->take(menu, i);
    }
    template<unsigned menu> static bool menuFocus(void* object, const bmw::Parcel& parcel) {
        bool active = false;
        if (!parcel.readBool(active)) return false;
        if (active) static_cast<Page*>(object)->tickSettings(menu);
        return true;
    }
    static bool askRestart(void*, const bmw::Parcel&);
    static bool askUninstall(void*, const bmw::Parcel&);
    void configureSettings();
    void tickSettings(unsigned);
    bool take(unsigned, unsigned);
    void retitle();
    void relabel();
    void unlabel(bool gone_only = false);
    void reicon();
    static bool receive(void*, const bmw::BasicString<unsigned short>&);
    void configure();
    void reportSilence();
    void subscribe();
    void requestCurrent();
    static void wake(void*, unsigned);
    static void proofDue(void*, unsigned);
    void leave();
    void finishDrawing();
    void startVisit(uint64_t);
    bool apply(const unsigned*, bool clearing = false);
    bool blank();
    void expireGet(unsigned, uint64_t);
    void reportGap(Subscription&, uint64_t);
    void reportPause(uint64_t);
    void reportDraw(uint64_t);
    void took(unsigned image, uint64_t since);
    void prove();
    void tick() { dispatch(1); }
    void rescue() { dispatch(2); }
    void dispatch(unsigned);
    void fail(const char*);
    bool update(uint64_t);
    void hurry();
    void writePermission();
    void requestReader(uint64_t, unsigned);
    void startProgram(const char*, uint64_t, bool beside = false);
    page_runtime::KeepAlive keep_;
    Task proof_, tick_, rescue_;
    page_runtime::Wakeup wakeup_, proofClock_;
    page_runtime::Notice notice_;
    Watching watching_;
    const Install install_;
    pthread_mutex_t lock_, cds_lock_;
    Subscription routes_[capacity];
    unsigned routeCount_;
    Permission permission_;
    Sample samples_[5];
    bool focused_, shown_, pending_, closing_, started_, failed_, hasImage_, subscribed_, proofDone_, drawn_, trial_;
    bool imagePending_, visitPending_;
    Screen& screen_;
    const char* titled_;
    const bool timing_;
    const unsigned readings_;
    unsigned images_[max_images];
    char texts_[max_texts][text_bytes];
    unsigned written_, icon_, writes_;  // writes_: images written since a button was pressed
    unsigned seen_, timer_, queued_, live_, blankTries_, guardTries_;
    unsigned faults_, readerStarts_, refused_, proofTries_, proofAsks_;
    uint64_t created_, entered_, firstQuery_, firstShown_, readerAsked_, ticked_;
    pid_t reader_;
    Program program_;
    uint64_t picked_;  // when a button was pressed, until the page it picked is drawn
    // where the time of that drawing went, for the log
    struct Turn { unsigned waited_ms, images_ms, slowest_ms, slowest_image; } turn_;
};
}
#endif
