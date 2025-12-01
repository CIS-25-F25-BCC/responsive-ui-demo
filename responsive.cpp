// responsive.cpp - Multi-threaded UI demo (STAYS RESPONSIVE during counting)
// This demonstrates how threads keep GUI applications responsive.
//
// Run this, click "Count to 1 Billion", and try to move the window.
// It works! The window stays responsive while counting happens in the background.

#include "minifb/include/MiniFB.h"
#include <cstdint>
#include <cstring>
#include <string>
#include <thread>
#include <atomic>

// Window dimensions
const int WIDTH = 400;
const int HEIGHT = 300;

// Colors
const uint32_t COLOR_BG = MFB_RGB(40, 40, 50);
const uint32_t COLOR_BUTTON = MFB_RGB(70, 130, 180);
const uint32_t COLOR_BUTTON_HOVER = MFB_RGB(100, 160, 210);
const uint32_t COLOR_CANCEL = MFB_RGB(220, 80, 80);
const uint32_t COLOR_CANCEL_HOVER = MFB_RGB(255, 100, 100);
const uint32_t COLOR_PROGRESS_BG = MFB_RGB(60, 60, 70);
const uint32_t COLOR_PROGRESS_FILL = MFB_RGB(50, 205, 50);
const uint32_t COLOR_TEXT = MFB_RGB(255, 255, 255);

// Shared state - MUST be atomic for thread safety!
std::atomic<bool> counting(false);
std::atomic<bool> cancelRequested(false);
std::atomic<long long> currentCount(0);
const long long TARGET = 1000000000LL;  // 1 billion

// Framebuffer
uint32_t buffer[WIDTH * HEIGHT];

// Simple rectangle drawing
void fillRect(int x, int y, int w, int h, uint32_t color) {
    for (int j = y; j < y + h && j < HEIGHT; j++) {
        for (int i = x; i < x + w && i < WIDTH; i++) {
            if (i >= 0 && j >= 0) {
                buffer[j * WIDTH + i] = color;
            }
        }
    }
}

// Draw a simple digit (7-segment style, very basic)
void drawDigit(int x, int y, int digit, uint32_t color, int scale = 2) {
    const uint8_t digits[10][5] = {
        {0b111, 0b101, 0b101, 0b101, 0b111}, // 0
        {0b010, 0b110, 0b010, 0b010, 0b111}, // 1
        {0b111, 0b001, 0b111, 0b100, 0b111}, // 2
        {0b111, 0b001, 0b111, 0b001, 0b111}, // 3
        {0b101, 0b101, 0b111, 0b001, 0b001}, // 4
        {0b111, 0b100, 0b111, 0b001, 0b111}, // 5
        {0b111, 0b100, 0b111, 0b101, 0b111}, // 6
        {0b111, 0b001, 0b001, 0b001, 0b001}, // 7
        {0b111, 0b101, 0b111, 0b101, 0b111}, // 8
        {0b111, 0b101, 0b111, 0b001, 0b111}, // 9
    };

    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            if (digits[digit][row] & (0b100 >> col)) {
                fillRect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

// Draw a number at position
void drawNumber(int x, int y, long long num, uint32_t color, int scale = 2) {
    std::string s = std::to_string(num);
    int charWidth = 4 * scale;
    for (size_t i = 0; i < s.length(); i++) {
        if (s[i] >= '0' && s[i] <= '9') {
            drawDigit(x + i * charWidth, y, s[i] - '0', color, scale);
        }
    }
}

void render(int mouseX, int mouseY) {
    // Clear background
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        buffer[i] = COLOR_BG;
    }

    // Title area
    fillRect(20, 20, 360, 30, MFB_RGB(50, 50, 60));

    // "Count to 1 Billion" button (only show when not counting)
    if (!counting) {
        int btnX = 100, btnY = 70, btnW = 200, btnH = 40;
        bool hover = (mouseX >= btnX && mouseX < btnX + btnW &&
                      mouseY >= btnY && mouseY < btnY + btnH);
        fillRect(btnX, btnY, btnW, btnH, hover ? COLOR_BUTTON_HOVER : COLOR_BUTTON);
    } else {
        // Show Cancel button while counting
        int btnX = 100, btnY = 70, btnW = 200, btnH = 40;
        bool hover = (mouseX >= btnX && mouseX < btnX + btnW &&
                      mouseY >= btnY && mouseY < btnY + btnH);
        fillRect(btnX, btnY, btnW, btnH, hover ? COLOR_CANCEL_HOVER : COLOR_CANCEL);
    }

    // Progress bar background
    int progX = 50, progY = 140, progW = 300, progH = 30;
    fillRect(progX, progY, progW, progH, COLOR_PROGRESS_BG);

    // Progress bar fill
    long long count = currentCount.load();
    int progress = (int)((count * 100) / TARGET);
    int fillW = (progW * progress) / 100;
    if (fillW > 0) {
        fillRect(progX, progY, fillW, progH, COLOR_PROGRESS_FILL);
    }

    // Current count display
    drawNumber(120, 200, count, COLOR_TEXT, 3);

    // Status indicator
    if (counting) {
        fillRect(180, 260, 40, 20, MFB_RGB(255, 165, 0)); // Orange = working
    } else if (count >= TARGET) {
        fillRect(180, 260, 40, 20, COLOR_PROGRESS_FILL);  // Green = done
    }
}

// THE WORKER FUNCTION - Runs in a separate thread!
// This counts to 1 billion WITHOUT blocking the UI.
void countToOneBillion() {
    counting = true;
    currentCount = 0;
    cancelRequested = false;

    for (long long i = 0; i <= TARGET; i++) {
        // Check if user clicked Cancel
        if (cancelRequested) {
            break;
        }

        // Update the shared counter
        // The main thread can read this value to update the display
        currentCount = i;
    }

    counting = false;
}

int main() {
    struct mfb_window* window = mfb_open("Responsive UI Demo (Multi-Threaded)", WIDTH, HEIGHT);
    if (!window) {
        return 1;
    }

    mfb_set_target_fps(60);

    bool wasPressed = false;
    std::thread* workerThread = nullptr;

    while (mfb_wait_sync(window)) {
        int mouseX = mfb_get_mouse_x(window);
        int mouseY = mfb_get_mouse_y(window);
        const uint8_t* mouseButtons = mfb_get_mouse_button_buffer(window);

        // Check for button click
        bool isPressed = mouseButtons[MOUSE_LEFT];
        if (isPressed && !wasPressed) {
            int btnX = 100, btnY = 70, btnW = 200, btnH = 40;
            if (mouseX >= btnX && mouseX < btnX + btnW &&
                mouseY >= btnY && mouseY < btnY + btnH) {

                if (!counting) {
                    // Start counting in a SEPARATE THREAD!
                    // This is the key difference from frozen.cpp
                    if (workerThread && workerThread->joinable()) {
                        workerThread->join();
                        delete workerThread;
                    }
                    workerThread = new std::thread(countToOneBillion);
                } else {
                    // Cancel was clicked
                    cancelRequested = true;
                }
            }
        }
        wasPressed = isPressed;

        // Render the UI - this happens every frame!
        // Unlike frozen.cpp, we can update the display continuously
        // because the main thread isn't blocked.
        render(mouseX, mouseY);

        if (mfb_update(window, buffer) != STATE_OK) {
            break;
        }
    }

    // Clean up the worker thread
    if (workerThread) {
        cancelRequested = true;
        if (workerThread->joinable()) {
            workerThread->join();
        }
        delete workerThread;
    }

    return 0;
}
