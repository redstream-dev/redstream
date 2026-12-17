/* Redstream: DeepStream name aliases (types, functions, enumerators, constants) for source compatibility.
 * Every name below is taken from NVIDIA's public DeepStream API reference; provenance is recorded in
 * docs/compat-matrix.md. Included by rds/rds_compat.h; not meant to be included directly.
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef RDS_COMPAT_ALIASES_H
#define RDS_COMPAT_ALIASES_H

#include <rds/rds.h>
#include <rds/rds-infer.h>
#include <rds/rds-infer-meta.h>

/* ---- NvBufSurface ---- */
typedef RdsBufSurface NvBufSurface;
typedef RdsBufSurfaceParams NvBufSurfaceParams;
typedef RdsBufSurfacePlaneParams NvBufSurfacePlaneParams;
typedef RdsBufSurfaceMappedAddr NvBufSurfaceMappedAddr;
typedef RdsBufSurfaceCreateParams NvBufSurfaceCreateParams;
typedef RdsBufSurfaceMemType NvBufSurfaceMemType;
typedef RdsBufSurfaceColorFormat NvBufSurfaceColorFormat;
typedef RdsBufSurfaceLayout NvBufSurfaceLayout;
typedef RdsBufSurfaceMemMapFlags NvBufSurfaceMemMapFlags;

#define NVBUF_MEM_DEFAULT RDS_BUF_MEM_DEFAULT
#define NVBUF_MEM_CUDA_PINNED RDS_BUF_MEM_HIP_PINNED
#define NVBUF_MEM_CUDA_DEVICE RDS_BUF_MEM_HIP_DEVICE
#define NVBUF_MEM_CUDA_UNIFIED RDS_BUF_MEM_HIP_UNIFIED
#define NVBUF_MEM_SURFACE_ARRAY RDS_BUF_MEM_SURFACE_ARRAY
#define NVBUF_MEM_HANDLE RDS_BUF_MEM_HANDLE
#define NVBUF_MEM_SYSTEM RDS_BUF_MEM_SYSTEM

#define NVBUF_COLOR_FORMAT_INVALID RDS_BUF_COLOR_FORMAT_INVALID
#define NVBUF_COLOR_FORMAT_GRAY8 RDS_BUF_COLOR_FORMAT_GRAY8
#define NVBUF_COLOR_FORMAT_YUV420 RDS_BUF_COLOR_FORMAT_YUV420
#define NVBUF_COLOR_FORMAT_NV12 RDS_BUF_COLOR_FORMAT_NV12
#define NVBUF_COLOR_FORMAT_RGBA RDS_BUF_COLOR_FORMAT_RGBA
#define NVBUF_COLOR_FORMAT_BGRA RDS_BUF_COLOR_FORMAT_BGRA
#define NVBUF_COLOR_FORMAT_RGBx RDS_BUF_COLOR_FORMAT_RGBx
#define NVBUF_COLOR_FORMAT_BGRx RDS_BUF_COLOR_FORMAT_BGRx
#define NVBUF_COLOR_FORMAT_RGB RDS_BUF_COLOR_FORMAT_RGB
#define NVBUF_COLOR_FORMAT_BGR RDS_BUF_COLOR_FORMAT_BGR
#define NVBUF_COLOR_FORMAT_LAST RDS_BUF_COLOR_FORMAT_LAST

#define NVBUF_LAYOUT_PITCH RDS_BUF_LAYOUT_PITCH
#define NVBUF_LAYOUT_BLOCK_LINEAR RDS_BUF_LAYOUT_BLOCK_LINEAR
#define NVBUF_MAP_READ RDS_BUF_MAP_READ
#define NVBUF_MAP_WRITE RDS_BUF_MAP_WRITE
#define NVBUF_MAP_READ_WRITE RDS_BUF_MAP_READ_WRITE

#define NvBufSurfaceCreate rds_buf_surface_create
#define NvBufSurfaceDestroy rds_buf_surface_destroy
#define NvBufSurfaceMap rds_buf_surface_map
#define NvBufSurfaceUnMap rds_buf_surface_unmap
#define NvBufSurfaceSyncForCpu rds_buf_surface_sync_for_cpu
#define NvBufSurfaceSyncForDevice rds_buf_surface_sync_for_device
#define NvBufSurfaceCopy rds_buf_surface_copy
#define NvBufSurfaceMemSet rds_buf_surface_memset

/* ---- NvBufSurfTransform ---- */
typedef RdsBufSurfTransform_Compute NvBufSurfTransform_Compute;
typedef RdsBufSurfTransform_Flip NvBufSurfTransform_Flip;
typedef RdsBufSurfTransform_Inter NvBufSurfTransform_Inter;
typedef RdsBufSurfTransform_Error NvBufSurfTransform_Error;
typedef RdsBufSurfTransform_Transform_Flag NvBufSurfTransform_Transform_Flag;
typedef RdsBufSurfTransformRect NvBufSurfTransformRect;
typedef RdsBufSurfTransformParams NvBufSurfTransformParams;
typedef RdsBufSurfTransformConfigParams NvBufSurfTransformConfigParams;
typedef RdsBufSurfTransform_Composite_Flag NvBufSurfTransform_Composite_Flag;
typedef RdsBufSurfTransformCompositeParams NvBufSurfTransformCompositeParams;

#define NvBufSurfTransformCompute_Default RdsBufSurfTransformCompute_Default
#define NvBufSurfTransformCompute_GPU RdsBufSurfTransformCompute_GPU
#define NvBufSurfTransformCompute_VIC RdsBufSurfTransformCompute_VIC

#define NvBufSurfTransform_None RdsBufSurfTransform_None
#define NvBufSurfTransform_Rotate90 RdsBufSurfTransform_Rotate90
#define NvBufSurfTransform_Rotate180 RdsBufSurfTransform_Rotate180
#define NvBufSurfTransform_Rotate270 RdsBufSurfTransform_Rotate270
#define NvBufSurfTransform_FlipX RdsBufSurfTransform_FlipX
#define NvBufSurfTransform_FlipY RdsBufSurfTransform_FlipY
#define NvBufSurfTransform_Transpose RdsBufSurfTransform_Transpose
#define NvBufSurfTransform_InvTranspose RdsBufSurfTransform_InvTranspose

#define NvBufSurfTransformInter_Nearest RdsBufSurfTransformInter_Nearest
#define NvBufSurfTransformInter_Bilinear RdsBufSurfTransformInter_Bilinear
#define NvBufSurfTransformInter_Algo1 RdsBufSurfTransformInter_Algo1
#define NvBufSurfTransformInter_Algo2 RdsBufSurfTransformInter_Algo2
#define NvBufSurfTransformInter_Algo3 RdsBufSurfTransformInter_Algo3
#define NvBufSurfTransformInter_Algo4 RdsBufSurfTransformInter_Algo4
#define NvBufSurfTransformInter_Default RdsBufSurfTransformInter_Default

#define NvBufSurfTransformError_ROI_Error RdsBufSurfTransformError_ROI_Error
#define NvBufSurfTransformError_Invalid_Params RdsBufSurfTransformError_Invalid_Params
#define NvBufSurfTransformError_Execution_Error RdsBufSurfTransformError_Execution_Error
#define NvBufSurfTransformError_Unsupported RdsBufSurfTransformError_Unsupported
#define NvBufSurfTransformError_Success RdsBufSurfTransformError_Success

#define NVBUFSURF_TRANSFORM_CROP_SRC RDS_BUFSURF_TRANSFORM_CROP_SRC
#define NVBUFSURF_TRANSFORM_CROP_DST RDS_BUFSURF_TRANSFORM_CROP_DST
#define NVBUFSURF_TRANSFORM_FILTER RDS_BUFSURF_TRANSFORM_FILTER
#define NVBUFSURF_TRANSFORM_FLIP RDS_BUFSURF_TRANSFORM_FLIP
#define NVBUFSURF_TRANSFORM_NORMALIZE RDS_BUFSURF_TRANSFORM_NORMALIZE
#define NVBUFSURF_TRANSFORM_ALLOW_ODD_CROP RDS_BUFSURF_TRANSFORM_ALLOW_ODD_CROP

#define NVBUFSURF_TRANSFORM_COMPOSITE RDS_BUFSURF_TRANSFORM_COMPOSITE
#define NVBUFSURF_TRANSFORM_BLEND RDS_BUFSURF_TRANSFORM_BLEND
#define NVBUFSURF_TRANSFORM_COMPOSITE_FILTER RDS_BUFSURF_TRANSFORM_COMPOSITE_FILTER

#define NvBufSurfTransform rds_buf_surf_transform
#define NvBufSurfTransformSetSessionParams rds_buf_surf_transform_set_session_params
#define NvBufSurfTransformGetSessionParams rds_buf_surf_transform_get_session_params
#define NvBufSurfTransformSetDefaultSession rds_buf_surf_transform_set_default_session
#define NvBufSurfTransformComposite rds_buf_surf_transform_composite

/* ---- OSD parameter structs ---- */
typedef RdsOSD_ColorParams NvOSD_ColorParams;
typedef RdsOSD_FontParams NvOSD_FontParams;
typedef RdsOSD_TextParams NvOSD_TextParams;
typedef RdsOSD_RectParams NvOSD_RectParams;
typedef RdsOSD_LineParams NvOSD_LineParams;
typedef RdsOSD_ArrowParams NvOSD_ArrowParams;
typedef RdsOSD_CircleParams NvOSD_CircleParams;
typedef RdsOSD_MaskParams NvOSD_MaskParams;
typedef RdsOSD_Arrow_Head_Direction NvOSD_Arrow_Head_Direction;
typedef RdsBbox_Coords NvBbox_Coords;
#ifndef START_HEAD
#define START_HEAD RDS_OSD_ARROW_START_HEAD
#endif
#ifndef END_HEAD
#define END_HEAD RDS_OSD_ARROW_END_HEAD
#endif
#ifndef BOTH_HEAD
#define BOTH_HEAD RDS_OSD_ARROW_BOTH_HEAD
#endif

/* ---- Metadata ---- */
typedef RdsBaseMeta NvDsBaseMeta;
typedef RdsBatchMeta NvDsBatchMeta;
typedef RdsFrameMeta NvDsFrameMeta;
typedef RdsObjectMeta NvDsObjectMeta;
typedef RdsClassifierMeta NvDsClassifierMeta;
typedef RdsLabelInfo NvDsLabelInfo;
typedef RdsDisplayMeta NvDsDisplayMeta;
typedef RdsUserMeta NvDsUserMeta;
typedef RdsMetaPool NvDsMetaPool;
typedef RdsMetaType NvDsMetaType;
typedef RdsMetaCopyFunc NvDsMetaCopyFunc;
typedef RdsMetaReleaseFunc NvDsMetaReleaseFunc;
typedef RdsMetaList NvDsMetaList;
typedef RdsFrameMetaList NvDsFrameMetaList;
typedef RdsObjectMetaList NvDsObjectMetaList;
typedef RdsClassifierMetaList NvDsClassifierMetaList;
typedef RdsLabelInfoList NvDsLabelInfoList;
typedef RdsUserMetaList NvDsUserMetaList;
typedef RdsDisplayMetaList NvDisplayMetaList;       /* sic: no "Ds" in DeepStream's name */
typedef RdsComp_BboxInfo NvDsComp_BboxInfo;
typedef RdsMeta NvDsMeta;

#define NVDS_INVALID_META RDS_INVALID_META
#define NVDS_BATCH_META RDS_BATCH_META
#define NVDS_FRAME_META RDS_FRAME_META
#define NVDS_OBJ_META RDS_OBJ_META
#define NVDS_DISPLAY_META RDS_DISPLAY_META
#define NVDS_CLASSIFIER_META RDS_CLASSIFIER_META
#define NVDS_LABEL_INFO_META RDS_LABEL_INFO_META
#define NVDS_USER_META RDS_USER_META
#define NVDSINFER_TENSOR_OUTPUT_META RDS_INFER_TENSOR_OUTPUT_META
#define NVDS_TRACKER_PAST_FRAME_META RDS_TRACKER_PAST_FRAME_META
#define NVDS_TRACKER_BATCH_REID_META RDS_TRACKER_BATCH_REID_META
#define NVDS_TRACKER_OBJ_REID_META RDS_TRACKER_OBJ_REID_META
#define NVDS_TRACKER_TERMINATED_LIST_META RDS_TRACKER_TERMINATED_LIST_META
#define NVDS_TRACKER_SHADOW_LIST_META RDS_TRACKER_SHADOW_LIST_META
#define NVDS_OBJ_VISIBILITY RDS_OBJ_VISIBILITY
#define NVDS_OBJ_IMAGE_FOOT_LOCATION RDS_OBJ_IMAGE_FOOT_LOCATION
#define NVDS_OBJ_WORLD_FOOT_LOCATION RDS_OBJ_WORLD_FOOT_LOCATION
#define NVDS_OBJ_IMAGE_CONVEX_HULL RDS_OBJ_IMAGE_CONVEX_HULL
#define NVDS_FRAME_META_NVDSANALYTICS RDS_FRAME_META_ANALYTICS
#define NVDS_OBJ_META_NVDSANALYTICS RDS_OBJ_META_ANALYTICS
#define NVDS_RESERVED_META RDS_RESERVED_META
#define NVDS_GST_CUSTOM_META RDS_GST_CUSTOM_META
#define NVDS_BATCH_GST_META RDS_BATCH_GST_META
#define NVDS_START_USER_META RDS_START_USER_META
#define NVDS_FORCE32_META RDS_FORCE32_META

/* Tracker target states: only the type name. DeepStream's enumerators are bare words (EMPTY, ACTIVE, ...); as
 * macros they would rewrite any identifier of that name in user code, so ported code uses RDS_TRACKER_STATE_*. */
typedef RdsTrackerState TRACKER_STATE;

/* Un-prefixed values: an earlier definition is kept only if it has the same value. */
#ifndef MAX_LABEL_SIZE
#define MAX_LABEL_SIZE RDS_MAX_LABEL_SIZE
#elif MAX_LABEL_SIZE != RDS_MAX_LABEL_SIZE
#error "MAX_LABEL_SIZE is already defined with a value Redstream does not use"
#endif
#ifndef MAX_ELEMENTS_IN_DISPLAY_META
#define MAX_ELEMENTS_IN_DISPLAY_META RDS_MAX_ELEMENTS_IN_DISPLAY_META
#elif MAX_ELEMENTS_IN_DISPLAY_META != RDS_MAX_ELEMENTS_IN_DISPLAY_META
#error "MAX_ELEMENTS_IN_DISPLAY_META is already defined with a value Redstream does not use"
#endif
#ifndef MAX_USER_FIELDS
#define MAX_USER_FIELDS RDS_MAX_USER_FIELDS
#elif MAX_USER_FIELDS != RDS_MAX_USER_FIELDS
#error "MAX_USER_FIELDS is already defined with a value Redstream does not use"
#endif
#ifndef MAX_RESERVED_FIELDS
#define MAX_RESERVED_FIELDS RDS_MAX_RESERVED_FIELDS
#elif MAX_RESERVED_FIELDS != RDS_MAX_RESERVED_FIELDS
#error "MAX_RESERVED_FIELDS is already defined with a value Redstream does not use"
#endif
#ifndef UNTRACKED_OBJECT_ID
#define UNTRACKED_OBJECT_ID RDS_UNTRACKED_OBJECT_ID
#elif UNTRACKED_OBJECT_ID != RDS_UNTRACKED_OBJECT_ID
#error "UNTRACKED_OBJECT_ID is already defined with a value Redstream does not use"
#endif

#define nvds_create_batch_meta rds_create_batch_meta
#define nvds_destroy_batch_meta rds_destroy_batch_meta
#define nvds_acquire_meta_lock rds_acquire_meta_lock
#define nvds_release_meta_lock rds_release_meta_lock
#define nvds_acquire_frame_meta_from_pool rds_acquire_frame_meta_from_pool
#define nvds_add_frame_meta_to_batch rds_add_frame_meta_to_batch
#define nvds_remove_frame_meta_from_batch rds_remove_frame_meta_from_batch
#define nvds_acquire_obj_meta_from_pool rds_acquire_obj_meta_from_pool
#define nvds_add_obj_meta_to_frame rds_add_obj_meta_to_frame
#define nvds_remove_obj_meta_from_frame rds_remove_obj_meta_from_frame
#define nvds_acquire_classifier_meta_from_pool rds_acquire_classifier_meta_from_pool
#define nvds_add_classifier_meta_to_object rds_add_classifier_meta_to_object
#define nvds_remove_classifier_meta_from_obj rds_remove_classifier_meta_from_obj
#define nvds_acquire_label_info_meta_from_pool rds_acquire_label_info_meta_from_pool
#define nvds_add_label_info_meta_to_classifier rds_add_label_info_meta_to_classifier
#define nvds_remove_label_info_meta_from_classifier rds_remove_label_info_meta_from_classifier
#define nvds_acquire_display_meta_from_pool rds_acquire_display_meta_from_pool
#define nvds_add_display_meta_to_frame rds_add_display_meta_to_frame
#define nvds_remove_display_meta_from_frame rds_remove_display_meta_from_frame
#define nvds_acquire_user_meta_from_pool rds_acquire_user_meta_from_pool
#define nvds_add_user_meta_to_batch rds_add_user_meta_to_batch
#define nvds_add_user_meta_to_frame rds_add_user_meta_to_frame
#define nvds_add_user_meta_to_obj rds_add_user_meta_to_obj
#define nvds_remove_user_meta_from_batch rds_remove_user_meta_from_batch
#define nvds_remove_user_meta_from_frame rds_remove_user_meta_from_frame
#define nvds_remove_user_meta_from_object rds_remove_user_meta_from_object
#define nvds_get_user_meta_type rds_get_user_meta_type
#define nvds_copy_obj_meta_list rds_copy_obj_meta_list
#define nvds_copy_display_meta_list rds_copy_display_meta_list
#define gst_buffer_get_nvds_batch_meta gst_buffer_get_rds_batch_meta

/* ---- Stream events (gst-nvevent) ---- */
typedef RdsEventType GstNvEventType;
#define GST_NVEVENT_PAD_ADDED RDS_EVENT_PAD_ADDED
#define GST_NVEVENT_PAD_DELETED RDS_EVENT_PAD_DELETED
#define GST_NVEVENT_STREAM_EOS RDS_EVENT_STREAM_EOS
#define GST_NVEVENT_STREAM_SEGMENT RDS_EVENT_STREAM_SEGMENT
#define GST_NVEVENT_STREAM_RESET RDS_EVENT_STREAM_RESET
#define GST_NVEVENT_STREAM_START RDS_EVENT_STREAM_START
#define gst_nvevent_new_pad_added rds_event_new_pad_added
#define gst_nvevent_new_pad_deleted rds_event_new_pad_deleted
#define gst_nvevent_new_stream_eos rds_event_new_stream_eos
#define gst_nvevent_new_stream_segment rds_event_new_stream_segment
#define gst_nvevent_new_stream_reset rds_event_new_stream_reset
#define gst_nvevent_new_stream_start rds_event_new_stream_start
#define gst_nvevent_parse_pad_added rds_event_parse_pad_added
#define gst_nvevent_parse_pad_deleted rds_event_parse_pad_deleted
#define gst_nvevent_parse_stream_eos rds_event_parse_stream_eos
#define gst_nvevent_parse_stream_segment rds_event_parse_stream_segment
#define gst_nvevent_parse_stream_reset rds_event_parse_stream_reset
#define gst_nvevent_parse_stream_start rds_event_parse_stream_start

/* ---- bus messages (gst-nvmessage.h) ---- */
#define gst_nvmessage_new_stream_eos rds_message_new_stream_eos
#define gst_nvmessage_is_stream_eos rds_message_is_stream_eos
#define gst_nvmessage_parse_stream_eos rds_message_parse_stream_eos

/* ---- nvinfer layer, network and object types (nvdsinfer.h) ---- */
#define NVDSINFER_MAX_DIMS RDS_INFER_MAX_DIMS
typedef RdsInferDims NvDsInferDims;
typedef RdsInferDimsCHW NvDsInferDimsCHW;
typedef RdsInferDataType NvDsInferDataType;
typedef RdsInferLayerInfo NvDsInferLayerInfo;
typedef RdsInferNetworkInfo NvDsInferNetworkInfo;
typedef RdsInferObjectDetectionInfo NvDsInferObjectDetectionInfo;
typedef RdsInferParseObjectInfo NvDsInferParseObjectInfo;

/* ---- nvinfer tensor output meta (gstnvdsinfer.h) ---- */
typedef RdsInferTensorMeta NvDsInferTensorMeta;

/* ---- nvdsanalytics metas (nvds_analytics_meta.h; ours: rds/rds-analytics-meta.h, libgstrds-analytics) ---- */
/* By struct tag, so this header needs neither the C++ definitions nor the analytics header: C++ code that reads the
 * fields includes rds/rds-analytics-meta.h too, where DeepStream code includes nvds_analytics_meta.h. */
typedef struct RdsAnalyticsFrameMeta NvDsAnalyticsFrameMeta;
typedef struct RdsAnalyticsObjInfo NvDsAnalyticsObjInfo;
/* DeepStream 8.0: the user meta types are the enum values (before 8.0 they were registered by name). */
#define NVDS_USER_FRAME_META_NVDSANALYTICS RDS_FRAME_META_ANALYTICS
#define NVDS_USER_OBJ_META_NVDSANALYTICS RDS_OBJ_META_ANALYTICS

/* ---- app YAML config helpers (nvds_yml_parser.h; ours: rds/rds-yml-parser.h, libgstrds-yml-parser) ---- */
/* As macros, so this header doesn't need rds-yml-parser.h: apps include it where DeepStream apps include
 * nvds_yml_parser.h. */
#define NvDsYamlParserStatus RdsYamlParserStatus
#define NVDS_YAML_PARSER_SUCCESS RDS_YAML_PARSER_SUCCESS
#define NVDS_YAML_PARSER_DISABLED RDS_YAML_PARSER_DISABLED
#define NVDS_YAML_PARSER_ERROR RDS_YAML_PARSER_ERROR
#define NvDsGieType RdsGieType
#define NVDS_GIE_PLUGIN_INFER RDS_GIE_PLUGIN_INFER
#define NVDS_GIE_PLUGIN_INFER_SERVER RDS_GIE_PLUGIN_INFER_SERVER
#define NvDsYamlCodecStatus RdsYamlCodecStatus
#define nvds_parse_file_source rds_parse_file_source
#define nvds_parse_uridecodebin rds_parse_uridecodebin
#define nvds_parse_rtsp_source rds_parse_rtsp_source
#define nvds_parse_v4l2src rds_parse_v4l2src
#define nvds_parse_multifilesrc rds_parse_multifilesrc
#define nvds_parse_alsasrc rds_parse_alsasrc
#define nvds_parse_streammux rds_parse_streammux
#define nvds_parse_tracker rds_parse_tracker
#define nvds_parse_osd rds_parse_osd
#define nvds_parse_tiler rds_parse_tiler
#define nvds_parse_gie rds_parse_gie
#define nvds_parse_egl_sink rds_parse_egl_sink
#define nvds_parse_3d_sink rds_parse_3d_sink
#define nvds_parse_file_sink rds_parse_file_sink
#define nvds_parse_fake_sink rds_parse_fake_sink
#define nvds_parse_source_list rds_parse_source_list
#define nvds_parse_gie_type rds_parse_gie_type
#define nvds_parse_codec_status rds_parse_codec_status
#define nvds_parse_nvv4l2h264enc rds_parse_h264enc
#define nvds_parse_nvv4l2h265enc rds_parse_h265enc

/* The custom bbox parser ABI aliases (nvdsinfer_custom_impl.h) are C++ and live in rds/rds_compat_infer.h. */

#endif /* RDS_COMPAT_ALIASES_H */
