project('gst-shm-ringbuffers', 'c', version: '1.0')

gst_dep = dependency('gstreamer-1.0', version: '>=1.18')
gst_video_dep = dependency('gstreamer-video-1.0', version: '>=1.18')

shm_ringbuffers_dep = dependency('shm_ringbuffers', required: true)

sources = [
  'gstshmringbuffersink.c',
  'gstshmringbuffersink.h',
  'plugin.c',
]

shared_library(
  'gstreamer-1.0-shmringbuffers',
  sources,
  dependencies: [gst_dep, gst_video_dep, shm_ringbuffers_dep],
  install: true,
  install_dir: join_paths(gst_dep.get_variable('pluginsdir'))
)
