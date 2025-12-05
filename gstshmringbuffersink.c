#include "gstshmringbuffersink.h"

#include <string.h>

GST_DEBUG_CATEGORY_STATIC (gst_shm_rb_sink_debug);
#define GST_CAT_DEFAULT gst_shm_rb_sink_debug

enum
{
  PROP_0,
  PROP_SHM_PATH,
  PROP_RING_NAME,
  PROP_WIDTH,
  PROP_HEIGHT,
  PROP_BPP,
};

#define DEFAULT_NUM_BUFFERS 8
#define DEFAULT_DROP_IF_FULL TRUE

/* Forward declarations */
static void     gst_shm_rb_sink_set_property (GObject *object,
                                              guint prop_id,
                                              const GValue *value,
                                              GParamSpec *pspec);
static void     gst_shm_rb_sink_get_property (GObject *object,
                                              guint prop_id,
                                              GValue *value,
                                              GParamSpec *pspec);
static gboolean gst_shm_rb_sink_start        (GstBaseSink *sink);
static gboolean gst_shm_rb_sink_stop         (GstBaseSink *sink);
static gboolean gst_shm_rb_sink_set_caps     (GstBaseSink *sink,
                                              GstCaps *caps);
static GstFlowReturn
               gst_shm_rb_sink_render        (GstBaseSink *sink,
                                              GstBuffer *buffer);

/* Pad template – RGBA only */
static GstStaticPadTemplate sink_template =
GST_STATIC_PAD_TEMPLATE ("sink",
  GST_PAD_SINK,
  GST_PAD_ALWAYS,
  GST_STATIC_CAPS (
    "video/x-raw, "
    "format = (string) RGBA, "
    "width = (int) [ 1, MAX ], "
    "height = (int) [ 1, MAX ], "
    "framerate = (fraction) [ 0/1, MAX ]"
  )
);

G_DEFINE_TYPE (GstShmRBSink, gst_shm_rb_sink, GST_TYPE_BASE_SINK);

static void
gst_shm_rb_sink_class_init (GstShmRBSinkClass *klass)
{
  GObjectClass    *gobject_class = G_OBJECT_CLASS (klass);
  GstBaseSinkClass *basesink_class = GST_BASE_SINK_CLASS (klass);

  gobject_class->set_property = gst_shm_rb_sink_set_property;
  gobject_class->get_property = gst_shm_rb_sink_get_property;

  g_object_class_install_property (gobject_class, PROP_SHM_PATH,
      g_param_spec_string ("shm-path", "Shared memory path",
                           "Path/name of the shm region used by shm_ringbuffers",
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property (gobject_class, PROP_RING_NAME,
      g_param_spec_string ("ring-name", "Ring name",
                           "Named ring within the shared memory",
                           NULL,
                           G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property (gobject_class, PROP_WIDTH,
      g_param_spec_uint ("width", "Width",
                         "Frame width (pixels)",
                         1, G_MAXUINT, 1920,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  g_object_class_install_property (gobject_class, PROP_HEIGHT,
      g_param_spec_uint ("height", "Height",
                         "Frame height (pixels)",
                         1, G_MAXUINT, 1080,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));


  g_object_class_install_property (gobject_class, PROP_BPP,
      g_param_spec_uint ("bpp", "Bytes per pixel",
                         "Number of bytes per pixel (4 for RGBA default)",
                         1, G_MAXUINT, 4,
                         G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

  basesink_class->start     = gst_shm_rb_sink_start;
  basesink_class->stop      = gst_shm_rb_sink_stop;
  basesink_class->set_caps  = gst_shm_rb_sink_set_caps;
  basesink_class->render    = gst_shm_rb_sink_render;

  // /* We want access to all buffers; live sink behavior */
  // GST_BASE_SINK_CLASS (klass)->sync = FALSE;

  gst_element_class_add_static_pad_template (GST_ELEMENT_CLASS (klass),
                                             &sink_template);

  gst_element_class_set_static_metadata (GST_ELEMENT_CLASS (klass),
      "shm_ringbuffers sink",
      "Sink/Video",
      "Sinks video frames (RGBA default) into a shm_ringbuffers ring",
      "Edward Flick <directrix1@gmail.com>");

  GST_DEBUG_CATEGORY_INIT (gst_shm_rb_sink_debug,
                           "shmringbuffersink", 0,
                           "shm_ringbuffers video sink");
}

static void
gst_shm_rb_sink_init (GstShmRBSink *self)
{
  self->shm_path      = NULL;
  self->ring_name     = NULL;
  self->width         = 1920;
  self->height        = 1080;
  self->bpp           = 4;
  self->vinfo_valid   = FALSE;

  self->srb_handle    = NULL;
  self->ring          = NULL;

  gst_video_info_init (&self->vinfo);
}

/* Property handling */

static void
gst_shm_rb_sink_set_property (GObject *object,
                              guint prop_id,
                              const GValue *value,
                              GParamSpec *pspec)
{
  GstShmRBSink *self = GST_SHM_RB_SINK (object);

  switch (prop_id) {
    case PROP_SHM_PATH:
      g_free (self->shm_path);
      self->shm_path = g_value_dup_string (value);
      break;
    case PROP_RING_NAME:
      g_free (self->ring_name);
      self->ring_name = g_value_dup_string (value);
      break;
    case PROP_WIDTH:
      self->width = g_value_get_uint (value);
      break;
    case PROP_HEIGHT:
      self->height = g_value_get_uint (value);
      break;
    case PROP_BPP:
      self->bpp = g_value_get_uint (value);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

static void
gst_shm_rb_sink_get_property (GObject *object,
                              guint prop_id,
                              GValue *value,
                              GParamSpec *pspec)
{
  GstShmRBSink *self = GST_SHM_RB_SINK (object);

  switch (prop_id) {
    case PROP_SHM_PATH:
      g_value_set_string (value, self->shm_path);
      break;
    case PROP_RING_NAME:
      g_value_set_string (value, self->ring_name);
      break;
    case PROP_WIDTH:
      g_value_set_uint (value, self->width);
      break;
    case PROP_HEIGHT:
      g_value_set_uint (value, self->height);
      break;
    case PROP_BPP:
      g_value_set_uint (value, self->bpp);
      break;
    default:
      G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
      break;
  }
}

/* BaseSink::start – open shm and ring */

static gboolean
gst_shm_rb_sink_start (GstBaseSink *bsink)
{
  GstShmRBSink *self = GST_SHM_RB_SINK (bsink);

  if (!self->shm_path || !self->ring_name) {
    GST_ERROR_OBJECT (self, "shm-path and ring-name must be set");
    return FALSE;
  }

  const size_t expected_size = (size_t) self->width * (size_t) self->height * self->bpp;

  /* Connect to shared memory host. */
  self->srb_handle = srb_client_new (self->shm_path);
  if (!self->srb_handle) {
    GST_ERROR_OBJECT (self, "Failed to open shm host at '%s'", self->shm_path);
    return FALSE;
  }

  /* Create or attach to ring as producer. */
  self->ring = srb_get_ring_by_description (self->srb_handle, self->ring_name);
  if (!self->ring) {
    GST_ERROR_OBJECT (self, "Failed to open ring '%s'", self->ring_name);
    srb_close (self->srb_handle);
    self->srb_handle = NULL;
    return FALSE;
  }

  self->ring_buf_size = self->ring->shared->buffer_size;
  if (self->ring_buf_size != expected_size) {
    GST_ERROR_OBJECT (self,
        "Ring buffer size %zu != expected frame size %zu (width=%u, height=%u)",
        self->ring_buf_size, expected_size, self->width, self->height);
    /* You might choose to fail here or just warn; I’d fail hard: */
    srb_close (self->srb_handle);
    self->ring = NULL;
    self->srb_handle = NULL;
    return FALSE;
  }

  GST_INFO_OBJECT (self,
      "Connected to shm='%s', ring='%s', buf_size=%zu, num_buffers=%u",
      self->shm_path, self->ring_name,
      self->ring_buf_size, self->ring->shared->num_buffers);

  return TRUE;
}

/* BaseSink::stop – cleanup */

static gboolean
gst_shm_rb_sink_stop (GstBaseSink *bsink)
{
  GstShmRBSink *self = GST_SHM_RB_SINK (bsink);

  self->ring = NULL;
  if (self->srb_handle) {
    srb_close (self->srb_handle);
    self->srb_handle = NULL;
  }

  self->vinfo_valid = FALSE;
  return TRUE;
}

/* BaseSink::set_caps – store video info, check against ring size */

static gboolean
gst_shm_rb_sink_set_caps (GstBaseSink *bsink, GstCaps *caps)
{
  GstShmRBSink *self = GST_SHM_RB_SINK (bsink);

  if (!gst_video_info_from_caps (&self->vinfo, caps)) {
    GST_ERROR_OBJECT (self, "Failed to parse video caps");
    return FALSE;
  }
  self->vinfo_valid = TRUE;

  if (GST_VIDEO_INFO_FORMAT (&self->vinfo) != GST_VIDEO_FORMAT_RGBA) {
    GST_ERROR_OBJECT (self, "Only RGBA is supported");
    return FALSE;
  }

  guint w = GST_VIDEO_INFO_WIDTH (&self->vinfo);
  guint h = GST_VIDEO_INFO_HEIGHT (&self->vinfo);

  size_t frame_size = (size_t)w * (size_t)h * 4;
  if (self->ring && self->ring_buf_size != frame_size) {
    GST_ERROR_OBJECT (self,
        "Caps frame_size %zu does not match ring buffer size %zu",
        frame_size, self->ring_buf_size);
    return FALSE;
  }

  GST_INFO_OBJECT (self,
      "Configured caps: %ux%u RGBA, frame_size=%zu",
      w, h, frame_size);

  return TRUE;
}

/* BaseSink::render – write frame into ring */

static GstFlowReturn
gst_shm_rb_sink_render (GstBaseSink *bsink, GstBuffer *buffer)
{
  GstShmRBSink *self = GST_SHM_RB_SINK (bsink);
  GstMapInfo map;

  if (!self->ring) {
    GST_ERROR_OBJECT (self, "Ring not initialized");
    return GST_FLOW_ERROR;
  }

  if (!gst_buffer_map (buffer, &map, GST_MAP_READ)) {
    GST_WARNING_OBJECT (self, "Failed to map buffer");
    return GST_FLOW_ERROR;
  }

  if (map.size < self->ring_buf_size) {
    GST_WARNING_OBJECT (self,
        "Mapped buffer size (%zu) < ring buffer size (%zu); dropping",
        map.size, self->ring_buf_size);
    gst_buffer_unmap (buffer, &map);
    return GST_FLOW_OK;
  }

  /* Obtain a writable slot in the ring. */
  void *dst = (void*)srb_producer_next_write_buffer (self->ring);

  memcpy (dst, map.data, self->ring_buf_size);

  gst_buffer_unmap (buffer, &map);

  return GST_FLOW_OK;
}
