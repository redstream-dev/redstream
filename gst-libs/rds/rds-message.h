/* Redstream: bus messages posted by Redstream elements (counterpart of DeepStream's gst-nvmessage; names from
 * NVIDIA's public API reference).
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef RDS_MESSAGE_H
#define RDS_MESSAGE_H

#include <gst/gst.h>
#include <rds/rds-prelude.h>

G_BEGIN_DECLS

/* Stream EOS: an element message (GST_MESSAGE_ELEMENT) that rdsstreammux posts when one of its sink pads receives
 * EOS. eos_stream_id is that pad's index (sink_N: N), the source_id of its frames. */
RDS_API GstMessage *rds_message_new_stream_eos (GstObject * obj, guint eos_stream_id);
/* TRUE if @message is a stream EOS message. */
RDS_API gboolean rds_message_is_stream_eos (GstMessage * message);
/* FALSE (output untouched) if @message is not a stream EOS message or lacks its stream id. eos_stream_id may be
 * NULL. */
RDS_API gboolean rds_message_parse_stream_eos (GstMessage * message, guint * eos_stream_id);

G_END_DECLS

#endif /* RDS_MESSAGE_H */
