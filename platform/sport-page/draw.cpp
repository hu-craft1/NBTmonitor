// SPDX-License-Identifier: GPL-3.0-only
// what is put on the screen: the images in their turns, the title, the texts and the fault codes' icon
#include "platform/idrive/text.hpp"
#include "platform/sport-page/page.hpp"

namespace sport_page {
// focus can change and a button can be pressed while the dispatcher waits for a model call to return
bool Page::apply(const unsigned* target, bool clearing) {
    const uint64_t asked = picked_;
    bool accepted = true;
    unsigned turn[max_images];
    for (unsigned i = 0; i < screen_.count(); ++i) turn[i] = screen_.rank(i, images_[i], target[i]);
    for (unsigned pass = 0; pass < 4; ++pass)
        for (unsigned i = 0; i < screen_.count(); ++i) {
            if (turn[i] != pass || images_[i] == target[i]) continue;
            imagePending_ = true;
            hasImage_ = true;
            ++writes_;
            pthread_mutex_unlock(&lock_);
            const uint64_t since = page_runtime::now_ms();
            const bool ok = updateModel(screen_.first()+i, bmw::ImageID(target[i]));
            pthread_mutex_lock(&lock_);
            took(target[i], since);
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
            if (picked_ != asked) return accepted;  // the rest belongs to a page no longer wanted
        }
    return accepted;
}

// the title follows the page the driver picked; like the images it is set outside the lock
void Page::retitle() {
    const char* title = screen_.title();
    if (!title || title == titled_) return;
    titled_ = title;
    // some head units draw the first letters of the title left of the screen
    char moved[text_bytes];
    snprintf(moved, sizeof moved, "  %s", title);
    pthread_mutex_unlock(&lock_);
    page_runtime::write_text(*this, title_model, moved);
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
        page_runtime::write_text(*this, model, next);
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

// gone_only keeps what the page now shown says too, and after a press of a button only what it words the same,
// so that no text of a page left lies on the new one
void Page::unlabel(bool gone_only) {
    for (unsigned i = 0; i < screen_.texts() && i < max_texts; ++i) {
        if (!((written_ >> i) & 1) || !texts_[i][0]) continue;
        const char* next = screen_.text(i);
        if (gone_only && (picked_ ? !strncmp(texts_[i], next, text_bytes - 1) : next[0] != 0)) continue;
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

void Page::took(unsigned image, uint64_t since) {
    const unsigned ms = unsigned(page_runtime::now_ms() - since);
    turn_.images_ms += ms;
    if (ms >= turn_.slowest_ms) turn_.slowest_ms = ms, turn_.slowest_image = image;
}

// from the press of a button to the new page being handed to the display
void Page::reportDraw(uint64_t now) {
    char message[128];
    snprintf(message, sizeof message,
             "page drawn %u ms after the press, %u images (waited %u ms, images %u ms, slowest %u: %u ms)",
             unsigned(now - picked_), writes_, turn_.waited_ms, turn_.images_ms, turn_.slowest_image, turn_.slowest_ms);
    picked_ = 0;
    note(message);
}
}
