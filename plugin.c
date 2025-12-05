#include <gst/gst.h>
#include "gstshmringbuffersink.h"

#ifndef PACKAGE
#define PACKAGE "shmringbuffersink"
#endif

static gboolean
plugin_init (GstPlugin *plugin)
{
  return gst_element_register (plugin,
                               "shmringbuffersink",
                               GST_RANK_NONE,
                               GST_TYPE_SHM_RB_SINK);
}

GST_PLUGIN_DEFINE (
    GST_VERSION_MAJOR,
    GST_VERSION_MINOR,
    shmringbuffersink,
    "shm_ringbuffers video sink",
    plugin_init,
    "1.0",
    "MIT",
    "shmringbuffersink",
    "https://github.com/directrix1/gst-shm-ringbuffers"
)
