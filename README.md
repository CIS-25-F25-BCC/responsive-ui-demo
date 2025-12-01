# Responsive UI Demo: Why Threads Matter

This demo shows why GUI applications need threads for long-running tasks.

## The Problem

When a GUI application does heavy work in the main thread, the window **freezes**:
- Can't move or resize the window
- Can't click buttons
- Progress bars don't update
- OS may show "Not Responding"

## The Solution

Run heavy work in a **separate thread**:
- Main thread handles UI events and rendering
- Worker thread does the computation
- UI stays responsive throughout

## Building

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

## Running

### Demo 1: Frozen UI (Single-Threaded)
```bash
./frozen
```
1. Click the blue button
2. Try to move the window - **it's frozen!**
3. Wait several seconds for counting to complete
4. Notice the counter jumps from 0 to 1 billion - no progress visible!

### Demo 2: Responsive UI (Multi-Threaded)
```bash
./responsive
```
1. Click the blue button
2. Move the window around - **it works!**
3. Watch the counter increment smoothly
4. Click the red "Cancel" button to stop early

## The Code Difference

### frozen.cpp (Single-Threaded)
```cpp
// When button clicked:
countToOneBillion();  // BLOCKS the main thread!
```

### responsive.cpp (Multi-Threaded)
```cpp
// When button clicked:
workerThread = new std::thread(countToOneBillion);  // Runs in background!
```

## Key Threading Concepts Demonstrated

1. **std::thread** - Creating a new thread
2. **std::atomic** - Thread-safe shared variables
3. **join()** - Waiting for thread to complete
4. **Cancellation pattern** - Using a flag to stop a thread

## Platform Notes

This demo uses [minifb](https://github.com/emoon/minifb), a minimal framebuffer library.
The source is included - no external dependencies needed!

- **macOS**: Works out of the box
- **Linux**: Requires X11 development headers (usually pre-installed)
- **Windows**: Works with MinGW or Visual Studio
