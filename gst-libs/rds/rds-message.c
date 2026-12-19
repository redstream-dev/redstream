/* Redstream: bus messages (see rds-message.h).
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#include "rds-message.h"

#define STREAM_EOS_NAME "rds-stream-eos"
#define FIELD_STREAM_ID "stream-id"

GstMessage *
rds_message_new_stream_eos (GstObject * obj, guint eos_stream_id)
{
  return gst_message_new_element (obj,
      gst_structure_new (STREAM_EOS_NAME, FIELD_STREAM_ID, G_TYPE_UINT, eos_stream_id, NULL));
}

gboolean
rds_message_is_stream_eos (GstMessage * message)
{
  const GstStructure *s;

  g_return_val_if_fail (GST_IS_MESSAGE (message), FALSE);

  if (GST_MESSAGE_TYPE (message) != GST_MESSAGE_ELEMENT)
    return FALSE;
  s = gst_message_get_structure (message);
  return s != NULL && gst_structure_has_name (s, STREAM_EOS_NAME);
}

gboolean
rds_message_parse_stream_eos (GstMessage * message, guint * eos_stream_id)
{
  guint id;

  if (!rds_message_is_stream_eos (message)
      || !gst_structure_get_uint (gst_message_get_structure (message), FIELD_STREAM_ID, &id))
    return FALSE;
  if (eos_stream_id)
    *eos_stream_id = id;
  return TRUE;
}
