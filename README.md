gst-shm-ringbuffers
===================

A GStreamer video sink that pipes RGBA video frames into an [shm_ringbuffer](https://github.com/directrix1/shm_ringbuffers) for simple usage by other local applications that support that library as a video frame source.

Building
========

This software currently requires a POSIX based shared memory implementation to function (so probably not Windows at the moment?), GStreamer, and [shm_ringbuffers](https://github.com/directrix1/shm_ringbuffers) to be available. It is written in C and uses [Meson Build system](https://mesonbuild.com/).

To build run (from within the source tree):

    meson setup builddir
    cd builddir
    ninja
    ninja install

Usage
=====

Do something like this:

    gst-launch-1.0 \
      videotestsrc is-live=true ! \
      video/x-raw,format=RGBA,width=1920,height=1080 ! \
      shmringbuffersink shm-path=/my_shm_region ring-name=video0

License and Attributions
========================

See the files [LICENSE.txt](LICENSE.txt) and [AUTHORS.md](AUTHORS.md) for further information. The just of it is the initial version of this was written by Edward Andrew Flick and released under the MIT License in January 2025.
