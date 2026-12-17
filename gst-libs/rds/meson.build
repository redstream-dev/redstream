# SPDX-License-Identifier: LGPL-2.1-or-later
rds_headers = files('rds-prelude.h', 'rds-compat-remap.h', 'rds_compat.h', 'rds-buf-surface.h',
  'rds-memory.h', 'rds-buffer-pool.h', 'rds-osd-types.h', 'rds-meta.h',
  'rds-gst-meta.h', 'rds-event.h', 'rds-message.h', 'rds-transform.h', 'rds.h', 'rds-compat-aliases.h',
  'rds-infer.h', 'rds-infer-meta.h', 'rds-infer-custom-impl.h', 'rds_compat_infer.h', 'rds-analytics-meta.h',
  'rds-yml-parser.h')
install_headers(rds_headers, subdir : 'redstream-' + api_version / 'rds')

hip_arch_args = []
foreach a : get_option('offload_arch').split(',')
  if a.strip() != ''
    hip_arch_args += '--offload-arch=' + a.strip()
  endif
endforeach
if hip_arch_args.length() == 0
  error('offload_arch is empty; pass e.g. -Doffload_arch=gfx1030')
endif
# Headers every HIP kernel includes (also rdsinfer's, gst/rdsinfer/meson.build).
rds_kernel_headers = files('rds-transform-private.h', 'rds-kernel-common.h')
# Not built with b_sanitize: a custom_target doesn't inherit it.
rds_kernels_raw = custom_target('rds-transform-kernels-raw',
  input : 'rds-transform-kernels.hip',
  output : 'rds-transform-kernels-raw.o',
  depfile : 'rds-transform-kernels-raw.d',
  depend_files : rds_kernel_headers,
  command : [amdclang, '-x', 'hip', hip_arch_args, '-fPIC', '-O2', '-std=c++17', '-fvisibility=hidden',
    '-D__HIP_PLATFORM_AMD__', '-I' + meson.current_source_dir(), '-MD', '-MF', '@DEPFILE@',
    '-c', '@INPUT@', '-o', '@OUTPUT@'])
# clang gives the HIP compilation-unit marker __hip_cuid_<hash> default visibility whatever -fvisibility says;
# make it local so libgstrds exports only its public API.
rds_kernels = custom_target('rds-transform-kernels',
  input : rds_kernels_raw,
  output : 'rds-transform-kernels.o',
  command : [objcopy, '--wildcard', '--localize-symbol=__hip_cuid_*', '@INPUT@', '@OUTPUT@'])

rds_sources = files('rds-compat-remap.c', 'rds-buf-surface.c', 'rds-memory.c',
  'rds-buffer-pool.c', 'rds-meta.c', 'rds-meta-copy.c', 'rds-gst-meta.c', 'rds-event.c', 'rds-message.c', 'rds-transform.c')
rds_c_args = ['-DG_LOG_DOMAIN="rds"', '-DBUILDING_RDS']
rds_private_deps = [gst_dep, gst_video_dep, hip_dep]

# HIP is linked privately; public headers never include it. gst-video is public (GstVideoFormat).
librds = library('gstrds-' + api_version,
  rds_sources,
  objects : rds_kernels,
  c_args : rds_c_args,
  include_directories : include_directories('..'),
  dependencies : rds_private_deps,
  gnu_symbol_visibility : 'hidden',
  version : meson.project_version(),
  install_rpath : rds_install_rpath,
  install : true)

# Static copy of the same library for tests that call private (hidden) symbols.
librds_internal = static_library('gstrds-internal',
  rds_sources,
  objects : rds_kernels,
  c_args : rds_c_args,
  include_directories : include_directories('..'),
  dependencies : rds_private_deps,
  gnu_symbol_visibility : 'hidden',
  pic : true,
  install : false)

rds_dep = declare_dependency(link_with : librds,
  include_directories : include_directories('..'),
  dependencies : [gst_dep, gst_video_dep])

rds_internal_dep = declare_dependency(link_with : librds_internal,
  include_directories : include_directories('..'),
  dependencies : [gst_dep, gst_video_dep, hip_dep])

import('pkgconfig').generate(librds,
  name : 'redstream-' + api_version,
  filebase : 'redstream-' + api_version,
  description : 'Redstream: DeepStream-compatible video analytics on AMD ROCm',
  subdirs : 'redstream-' + api_version,
  requires : ['gstreamer-1.0 >= 1.28', 'gstreamer-video-1.0 >= 1.28'])

# libgstrds-analytics: rdsanalytics' metas (C++ structs, DeepStream-shaped) with their create, copy and release
# functions and the C API over them. A small C++ library of its own, so libgstrds stays C. Always shared: the user
# metas hold pointers to its copy and release functions, which must outlive the code that attached them.
librds_analytics = shared_library('gstrds-analytics-' + api_version,
  'rds-analytics-meta.cpp',
  cpp_args : ['-DG_LOG_DOMAIN="rds"', '-DBUILDING_RDS'],
  include_directories : include_directories('..'),
  dependencies : [rds_dep],
  gnu_symbol_visibility : 'hidden',
  link_args : ['-Wl,--version-script=' + meson.current_source_dir() / 'rds-analytics.map'],
  link_depends : 'rds-analytics.map',
  version : meson.project_version(),
  install_rpath : rds_install_rpath,
  install : true)

rds_analytics_dep = declare_dependency(link_with : librds_analytics,
  include_directories : include_directories('..'),
  dependencies : [rds_dep])

import('pkgconfig').generate(librds_analytics,
  name : 'redstream-analytics-' + api_version,
  filebase : 'redstream-analytics-' + api_version,
  description : 'Redstream: the rdsanalytics metadata (C++ structs and their C API)',
  subdirs : 'redstream-' + api_version,
  requires : ['redstream-' + api_version])

# libgstrds-yml-parser: rds_parse_* (DeepStream's nvds_yml_parser), which sets element properties from groups of an
# app's YAML config. A library of its own, as on DeepStream, so libgstrds doesn't need libyaml; built only when
# libyaml is found. The YAML reader is the plugins' (gst/common), compiled in.
rds_yml_parser_enabled = yaml_dep.found()
if rds_yml_parser_enabled
  librds_yml_parser = shared_library('gstrds-yml-parser-' + api_version,
    'rds-yml-parser.c', meson.project_source_root() / 'gst' / 'common' / 'rds-keyfile-yaml.c',
    c_args : ['-DG_LOG_DOMAIN="rds"', '-DBUILDING_RDS'],
    include_directories : [include_directories('..'), include_directories('../../gst/common')],
    dependencies : [gst_dep, yaml_dep],
    gnu_symbol_visibility : 'hidden',
    version : meson.project_version(),
    install : true)

  rds_yml_parser_dep = declare_dependency(link_with : librds_yml_parser,
    include_directories : include_directories('..'),
    dependencies : [gst_dep])

  import('pkgconfig').generate(librds_yml_parser,
    name : 'redstream-yml-parser-' + api_version,
    filebase : 'redstream-yml-parser-' + api_version,
    description : 'Redstream: element properties from an app\'s YAML config (nvds_yml_parser counterpart)',
    subdirs : 'redstream-' + api_version,
    requires : ['gstreamer-1.0 >= 1.28'])
endif
