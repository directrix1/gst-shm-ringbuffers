#pragma once

#include <gst/gst.h>
#include <gst/base/gstbasesink.h>
#include <gst/video/video.h>
#include <shm_ringbuffers.h>

G_BEGIN_DECLS

#define GST_TYPE_SHM_RB_SINK            (gst_shm_rb_sink_get_type())
#define GST_SHM_RB_SINK(obj)            (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_SHM_RB_SINK,GstShmRBSink))
#define GST_SHM_RB_SINK_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_SHM_RB_SINK,GstShmRBSinkClass))
#define GST_IS_SHM_RB_SINK(obj)         (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_SHM_RB_SINK))
#define GST_IS_SHM_RB_SINK_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_SHM_RB_SINK))

typedef struct _GstShmRBSink      GstShmRBSink;
typedef struct _GstShmRBSinkClass GstShmRBSinkClass;

struct _GstShmRBSink {
  GstBaseSink parent;

  /* GObject properties */
  gchar *shm_path;
  gchar *ring_name;
  guint width;
  guint height;
  guint bpp;        /* bytes per pixel, 4 for RGBA */

  /* Video info from caps */
  GstVideoInfo vinfo;
  gboolean vinfo_valid;

  /* shm_ringbuffers handles */
  SRBHandle              srb_handle;
  struct ShmRingBuffer  *ring;     /* per-ring handle */
  size_t                 ring_buf_size;
};

struct _GstShmRBSinkClass {
  GstBaseSinkClass parent_class;
};

GType gst_shm_rb_sink_get_type (void);

G_END_DECLS
