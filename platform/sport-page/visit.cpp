// SPDX-License-Identifier: GPL-3.0-only
// keep accepted model selections across focus changes
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::fail(const char* reason) {
    reportSilence();
    failed_ = true;
    shown_ = false;
    ++faults_;
    note(reason);
    clearRequests();
}

void Page::leave() {
    clearRequests();
    if (!failed_) reportSilence();
    for (unsigned i = 0; i < routeCount_; ++i) routes_[i].poll.blur();
    visitPending_ = started_ = false;
    finishDrawing();
}

void Page::finishDrawing() {
    if (!trial_ || imagePending_) return;
    endDrawing(install_, false);
    trial_ = false;
}

void Page::startVisit(uint64_t now) {
    blankTries_ = 0;
    if (!shown_ && !hasImage_) return;
    const Owner who = drawn_ ? ours : owner(install_);
    if (who == unknown || (!drawn_ && who == ours && !beginDrawing())) {
        if (++guardTries_ < 3) {
            visitPending_ = true;
        } else {
            // without the guard no model may change, so the last images stay until the next visit
            fail("display guard unavailable");
        }
        return;
    }
    trial_ = !drawn_ && who == ours;
    started_ = true;
    titled_ = 0;
    written_ = icon_ = 0;
    screen_.enter();
    entered_ = now;
    memset(samples_, 0, sizeof samples_);
    for (unsigned i = 0; i < routeCount_; ++i) {
        routes_[i].poll.refresh();
        routes_[i].received_ms = 0;
    }
    clearRequests();
    firstQuery_ = firstShown_ = readerAsked_ = 0;
    seen_ = permission_.mask = readerStarts_ = refused_ = 0;
}

// focus can change while the dispatcher waits for a model call to return.
// what covers most of the page goes first, so a page picked shows with the first writes
bool Page::apply(const unsigned* target, bool clearing) {
    bool accepted = true;
    for (unsigned pass = 0; pass < 2; ++pass)
        for (unsigned i = 0; i < screen_.count(); ++i) {
            if (screen_.early(i) != !pass || images_[i] == target[i]) continue;
            imagePending_ = true;
            hasImage_ = true;
            ++writes_;
            pthread_mutex_unlock(&lock_);
            const bool ok = updateModel(screen_.first()+i, bmw::ImageID(target[i]));
            pthread_mutex_lock(&lock_);
            imagePending_ = false;
            images_[i] = ok ? target[i] : 0;
            if (!started_) {
                finishDrawing();
                return true;
            }
            if (!ok) {
                if (!clearing) return false;
                accepted = false;
            }
        }
    return accepted;
}

// the title follows the page the driver picked; like the images it is set outside the lock
void Page::retitle() {
    const char* title = screen_.title();
    if (!title || title == titled_) return;
    titled_ = title;
    pthread_mutex_unlock(&lock_);
    updateModel(title_model, title);
    pthread_mutex_lock(&lock_);
}

// a text is written again only when it changed; one the display refuses is left until it changes
void Page::relabel() {
    for (unsigned i = 0; i < screen_.texts() && i < max_texts; ++i) {
        const char* text = screen_.text(i);
        if ((written_ >> i) & 1 && !strncmp(texts_[i], text, text_bytes - 1)) continue;
        char next[text_bytes];
        snprintf(next, sizeof next, "%s", text);
        memcpy(texts_[i], next, sizeof next);
        written_ |= 1u << i;
        const unsigned model = screen_.textModel(i);
        pthread_mutex_unlock(&lock_);
        updateModel(model, next);
        pthread_mutex_lock(&lock_);
        if (!started_ || !shown_) return;
    }
}

void Page::reicon() {
    const unsigned model = screen_.iconModel(), wanted = screen_.icon();
    if (!model || wanted == icon_) return;
    icon_ = wanted;
    pthread_mutex_unlock(&lock_);
    updateModel(model, bmw::ImageID(wanted));
    pthread_mutex_lock(&lock_);
}

// no text stays over an empty page; gone_only: only those the page now shown no longer has
void Page::unlabel(bool gone_only) {
    for (unsigned i = 0; i < screen_.texts() && i < max_texts; ++i) {
        if (!((written_ >> i) & 1) || !texts_[i][0] || (gone_only && screen_.text(i)[0])) continue;
        texts_[i][0] = 0;
        const unsigned model = screen_.textModel(i);
        pthread_mutex_unlock(&lock_);
        updateModel(model, "");
        pthread_mutex_lock(&lock_);
    }
}

bool Page::blank() {
    if (blankTries_ < 5) ++blankTries_;
    unsigned empty[max_images];
    screen_.blank(empty);
    const bool ok = apply(empty, true);
    unlabel();
    if (started_ && ok) hasImage_ = false;
    return ok;
}
}
