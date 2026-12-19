# SPDX-License-Identifier: LGPL-2.1-or-later
common_test_env = {
  'LSAN_OPTIONS' : 'suppressions=@0@:print_suppressions=0'.format(meson.current_source_dir() / 'lsan.supp'),
  # Let impossible allocations return NULL under ASan, as they do with glibc (buf_surface tests this).
  # use_sigaltstack=0: Mesa's LLVM (loaded by the VA driver) installs its own malloc'd alternate signal stack on
  # the threads it runs on, and ASan then tries to munmap that buffer when the thread exits ("unable to unmmap",
  # EINVAL).
  'ASAN_OPTIONS' : 'halt_on_error=1:abort_on_error=1:print_summary=1:allocator_may_return_null=1:use_sigaltstack=0',
  'UBSAN_OPTIONS' : 'halt_on_error=1:abort_on_error=1:print_stacktrace=1',
  # ROCm 10.1: with more HIP streams than hardware queues (GPU_MAX_HW_QUEUES, default 4), an SDMA copy now and then
  # faults on an address that is none of ours ("Memory access fault by GPU ... on address 0x401000"; seen in
  # memory_hip's concurrent views test, ~2 % of runs). Copies done by blit kernels instead avoid it, at no measured
  # cost on the gfx1036 iGPU; more queues avoid it too but slow pipelines down.
  'HSA_ENABLE_SDMA' : '0',
  # ROCm 10.1 on the gfx1036 iGPU, under host load: a kernel's writes now and then don't reach the next kernel on the
  # same stream (stale or NaN outputs, no error; see AGENTS.md). Uncached GPU mappings avoid it.
  'HSA_DISABLE_CACHE' : '1',
}
# Sanitized plugins can't be loaded by gst-plugin-scanner (not linked with the ASan runtime): scan in-process.
# b_sanitize was a string option ('none', 'address,undefined') before meson 1.8 and is an array option since;
# formatting it to a string and looking for 'address' works with both.
asan = '@0@'.format(get_option('b_sanitize')).contains('address')
if asan
  common_test_env += {'GST_REGISTRY_FORK' : 'no'}
  # MIGraphX dlopens its GPU target (<libdir>/migraphx/lib/libmigraphx_gpu.so) through its own RUNPATH
  # ($ORIGIN/../lib/migraphx/lib). ASan's dlopen interceptor makes the runtime the caller, so that RUNPATH isn't
  # searched: name the directory explicitly.
  if rds_infer_enabled
    common_test_env += {'LD_LIBRARY_PATH' : migraphx_libdir / 'migraphx' / 'lib'}
  endif
endif
# Element tests load our plugins from the build tree (scanned recursively) next to the stock system plugins,
# with a private registry so the user's cache is never touched.
test_env = environment(common_test_env + {
  'GST_PLUGIN_PATH_1_0' : meson.project_build_root() / 'gst',
  'GST_REGISTRY_1_0' : meson.current_build_dir() / 'registry.bin',
})
# Tests linking rds_internal_dep (a static libgstrds) must never load our plugin, which pulls in the shared
# libgstrds: with a stale registry and GST_REGISTRY_FORK=no, gst_init would scan (load) it in-process. They use
# no elements at all, so they get no plugin paths (neither ours nor the system's) and a registry of their own.
internal_test_env = environment(common_test_env + {
  'GST_PLUGIN_PATH_1_0' : '',
  'GST_PLUGIN_SYSTEM_PATH_1_0' : '',
  'GST_REGISTRY_1_0' : meson.current_build_dir() / 'registry-internal.bin',
})

# gst_check_dep: GstHarness-based tests (meta_copy, event).
test_deps = [rds_dep, gst_check_dep, hip_dep]

# GPU-free tests (hosted CI runs `meson test --suite cpu`): no device needed at run time, but building still
# needs the ROCm headers and libamdhip64.
cpu_tests = ['compat_remap', 'compat_header', 'compat_header_nomacros', 'buf_surface', 'memory', 'surface_view',
  'buffer_pool', 'allocation', 'meta_batch', 'meta_children',
  'meta_copy', 'event', 'compat_meta', 'compat_aliases', 'transform_params']
foreach t : cpu_tests
  test(t, executable(t, 'check' / (t + '.c'), dependencies : test_deps),
    suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
endforeach

# plugin_load also checks that rdsinfer, rdstracker and rdsosd load when the build has them.
test('plugin_load', executable('plugin_load', 'check' / 'plugin_load.c', dependencies : test_deps,
    c_args : ['-DRDS_HAVE_INFER=@0@'.format(rds_infer_enabled ? 1 : 0),
      '-DRDS_HAVE_TRACKER=@0@'.format(rds_tracker_enabled ? 1 : 0),
      '-DRDS_HAVE_OSD=@0@'.format(rds_osd_enabled ? 1 : 0)]),
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)

# GPU-free tests that call private library symbols: they link only the static internal copy of libgstrds
# (never rds_dep too, see internal_gpu_tests below).
internal_cpu_tests = ['transform_validate']
foreach t : internal_cpu_tests
  test(t, executable(t, 'check' / (t + '.c'), dependencies : [rds_internal_dep]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
endforeach

# rdsmultistreamtiler's layout core: grids, cells and meta scaling (no GStreamer, no GPU).
test('tiler_layout', executable('tiler_layout', 'check' / 'tiler_layout.c', dependencies : [rdstiler_core_dep]),
  suite : 'cpu', env : internal_test_env, protocol : 'tap')

# DeepStream apps are often C++: check that the compat header builds and works there too.
test('compat_cpp', executable('compat_cpp', 'check' / 'compat_cpp.cpp', dependencies : [rds_dep]),
  suite : 'cpu', env : test_env, protocol : 'tap')

# Tests that need a ROCm device; each skips itself when none is visible.
gpu_tests = ['gpu_smoke', 'buf_surface_hip', 'memory_hip', 'buffer_pool_hip']
foreach t : gpu_tests
  test(t, executable(t, 'check' / (t + '.c'), dependencies : test_deps),
    suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)
endforeach

# rds_buf_surf_transform_composite, checked against rds_buf_surf_transform (public API only).
test('transform_composite', executable('transform_composite', 'check' / 'transform_composite.c',
    dependencies : test_deps + [cc.find_library('m', required : false)]),
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)

# GPU tests that call private library symbols link the static internal copy of libgstrds instead.
# Such a test must never also link rds_dep, nor load one of our plugins in-process (the plugin pulls in the
# shared libgstrds): two copies of the library register the same GTypes twice. internal_test_env makes sure.
# transform_hip's CPU reference (transform-ref.h) needs libm.
internal_gpu_tests = ['kernel_smoke', 'transform_hip']
foreach t : internal_gpu_tests
  test(t, executable(t, 'check' / (t + '.c'),
      dependencies : [rds_internal_dep, gst_check_dep, hip_dep, cc.find_library('m', required : false)]),
    suite : 'gpu', env : internal_test_env, protocol : 'tap', is_parallel : false, timeout : 120)
endforeach

# Element tests that also exercise plugin-internal helpers (compiled in; they hold no GTypes, so linking the shared
# libgstrds next to the loaded plugin is fine). One executable, split by GLib test path into the two suites.
element_videoconvert_exe = executable('element_videoconvert',
  'check' / 'element_videoconvert.c', rdsvideo_util_src,
  dependencies : test_deps + [gst_base_dep, gst_video_dep, cc.find_library('m', required : false)])
test('element_videoconvert_cpu', element_videoconvert_exe, args : ['-p', '/cpu/videoconvert'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_videoconvert', element_videoconvert_exe, args : ['-p', '/gpu/videoconvert'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)

element_videodec_exe = executable('element_videodec', 'check' / 'element_videodec.c',
  dependencies : test_deps + [gst_app_dep, gst_video_dep])
test('element_videodec_cpu', element_videodec_exe, args : ['-p', '/cpu/videodec'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_videodec', element_videodec_exe, args : ['-p', '/gpu/videodec'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 300, depends : rds_plugins)

element_streammux_exe = executable('element_streammux', 'check' / 'element_streammux.c',
  dependencies : test_deps + [gst_base_dep, gst_app_dep, gst_video_dep, cc.find_library('m', required : false)])
test('element_streammux_cpu', element_streammux_exe, args : ['-p', '/cpu/mux'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_streammux', element_streammux_exe, args : ['-p', '/gpu/mux'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 180, depends : rds_plugins)

# rds_parse_* (libgstrds-yml-parser) on YAML files the test writes, with stock elements and ours.
if rds_yml_parser_enabled
  test('yml_parser', executable('yml_parser', 'check' / 'yml_parser.c',
      dependencies : [rds_yml_parser_dep, rds_dep, gst_dep]),
    suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
endif

# shared by the pipeline tests
pipeline_deps = test_deps + [gst_app_dep, gst_video_dep, cc.find_library('m', required : false)]

if rds_infer_enabled
  # The config parser on its own, against the corpus in check/infer-configs (and the rds-test3 sample's config, once
  # YOLO11n's labels are fetched); also checks that docs/elements/rdsinfer-config.md lists every config key as the
  # key table does. It uses no GStreamer, so it gets the environment without plugin paths.
  test('infer_config', executable('infer_config', 'check' / 'infer_config.c',
      dependencies : [rdsinfer_core_dep],
      link_language : 'cpp',
      c_args : [
        '-DRDS_INFER_CONFIGS="@0@"'.format(meson.current_source_dir() / 'check' / 'infer-configs'),
        '-DRDS_TEST_SAMPLE_PGIE_CONFIG="@0@"'.format(
          meson.project_source_root() / 'samples' / 'rds-test3' / 'rds_test3_pgie_config.yml'),
        '-DRDS_TEST_CACHE_MODELS="@0@"'.format(meson.project_source_root() / '.cache' / 'models'),
        '-DRDS_CONFIG_DOC="@0@"'.format(meson.project_source_root() / 'docs' / 'elements' / 'rdsinfer-config.md'),
      ]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  # The built-in YOLO parser and the detection post-processing, against hand-computed cases and a naive reference
  # (check/infer-post-ref.h). Prints the parser and post-processing times on a YOLO11n-sized output.
  test('infer_post', executable('infer_post', 'check' / 'infer_post.c',
      dependencies : [rdsinfer_core_dep],
      link_language : 'cpp'),
    suite : 'cpu', env : internal_test_env, protocol : 'tap', timeout : 120)
  # The secondary-mode geometry: object selection, crop rects, the crop letterbox and the mapping back to the frame.
  test('infer_units', executable('infer_units', 'check' / 'infer_units.c',
      dependencies : [rdsinfer_core_dep],
      link_language : 'cpp'),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  # The engine set's program batch sizes (dynamic-batch).
  test('infer_engine_set', executable('infer_engine_set', 'check' / 'infer_engine_set.c',
      dependencies : [rdsinfer_core_dep],
      link_language : 'cpp'),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  # The secondary-mode per-object cache: when tracked objects are due, eviction, stale completions, a second thread.
  test('infer_cache', executable('infer_cache', 'check' / 'infer_cache.c',
      dependencies : [rdsinfer_core_dep],
      link_language : 'cpp'),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  # The preprocessing kernel against its CPU reference (check/infer-preprocess-ref.h) and against
  # rds_buf_surf_transform; prints the max differences and the batch timing. Internal: the static libgstrds only.
  test('infer_preprocess', executable('infer_preprocess', 'check' / 'infer_preprocess.c',
      dependencies : [rds_internal_dep, rdsinfer_core_dep, rdsinfer_preprocess_dep, hip_dep,
        cc.find_library('m', required : false)],
      link_language : 'cpp'),
    suite : 'gpu', env : internal_test_env, protocol : 'tap', is_parallel : false, timeout : 300)
  # The MIGraphX engine and its program cache on the committed scale2 models (gpu), and its ONNX reader (cpu). The
  # YOLO11n and YOLO11n-cls cases (their own entry) run only once tests/models/fetch-yolo11n.sh (and
  # fetch-yolo11n-cls.sh) have fetched the models; they cache
  # its programs in the build directory. A first YOLO11n compile takes about 70 s on a small GPU with cold kernel
  # caches, about 30 s warm (the test keeps the MIOpen and comgr caches in the build directory).
  infer_engine_exe = executable('infer_engine', 'check' / 'infer_engine.c',
    dependencies : [rdsinfer_core_dep, hip_dep, gst_dep, cc.find_library('m', required : false)],
    link_language : 'cpp',
    c_args : [
      '-DRDS_TEST_MODELS="@0@"'.format(meson.current_source_dir() / 'models'),
      '-DRDS_TEST_CACHE_MODELS="@0@"'.format(meson.project_source_root() / '.cache' / 'models'),
      '-DRDS_TEST_BUILD_DIR="@0@"'.format(meson.current_build_dir()),
    ])
  # Include nested tensor-size boundary cases as well as direct engine tests.
  test('infer_engine_cpu', infer_engine_exe, args : ['-r', '/cpu/infer-engine'],
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  test('infer_engine', infer_engine_exe, args : ['-p', '/gpu/infer-engine'],
    suite : 'gpu', env : internal_test_env, protocol : 'tap', is_parallel : false, timeout : 120)
  test('infer_engine_yolo', infer_engine_exe, args : ['-p', '/gpu/infer-yolo'],
    suite : ['gpu', 'yolo'], env : internal_test_env, protocol : 'tap', is_parallel : false, timeout : 900)

  # Test parser modules (never installed), loaded by path. The fixture is a DeepStream-style parser compiled against
  # the compat header, from two translation units that both include the parser header; the same sources are built
  # again with hidden visibility. The no-ABI module lacks the version symbol, the bad-ABI one has a wrong version,
  # and the dep-ABI one gets it only from a helper library it links. compat-only is C++ that includes only
  # rds_compat.h.
  fixture_parser_src = files('check' / 'infer-parser-fixture.cpp', 'check' / 'infer-parser-fixture-boxes.cpp')
  fixture_parser_deps = [rds_dep.partial_dependency(compile_args : true, includes : true)]
  noabi_src = files('check' / 'infer-parser-noabi.c')
  infer_parser_fixture = shared_module('infer-parser-fixture', fixture_parser_src,
    cpp_args : ['-DUSE_REDSTREAM'], dependencies : fixture_parser_deps)
  infer_parser_hidden = shared_module('infer-parser-hidden', fixture_parser_src,
    cpp_args : ['-DUSE_REDSTREAM'], dependencies : fixture_parser_deps, gnu_symbol_visibility : 'hidden')
  infer_parser_noabi = shared_module('infer-parser-noabi', noabi_src)
  infer_parser_badabi = shared_module('infer-parser-badabi', noabi_src, c_args : ['-DRDS_TEST_ABI_VERSION=999'])
  infer_parser_abihelper = shared_library('infer-parser-abihelper', noabi_src,
    c_args : ['-DRDS_TEST_ABI_HELPER', '-DRDS_TEST_ABI_VERSION=1'])
  infer_parser_depabi = shared_module('infer-parser-depabi', noabi_src, c_args : ['-DRDS_TEST_ABI_FROM_DEP'],
    link_with : infer_parser_abihelper)
  infer_compat_only = shared_module('infer-compat-only', 'check' / 'infer-compat-only.cpp',
    dependencies : fixture_parser_deps)
  # export_dynamic: this executable's own copy of the version symbol is visible to dlsym, so the no-ABI test
  # checks that the loader looks only in the module.
  test('infer_abi', executable('infer_abi', 'check' / 'infer_abi.cpp', 'check' / 'infer_abi_noleak.cpp',
      dependencies : [rds_dep, rdsinfer_core_dep],
      export_dynamic : true,
      cpp_args : [
        '-DRDS_TEST_PARSER_FIXTURE="@0@"'.format(infer_parser_fixture.full_path()),
        '-DRDS_TEST_PARSER_HIDDEN="@0@"'.format(infer_parser_hidden.full_path()),
        '-DRDS_TEST_PARSER_NOABI="@0@"'.format(infer_parser_noabi.full_path()),
        '-DRDS_TEST_PARSER_BADABI="@0@"'.format(infer_parser_badabi.full_path()),
        '-DRDS_TEST_PARSER_DEPABI="@0@"'.format(infer_parser_depabi.full_path()),
        '-DRDS_TEST_COMPAT_ONLY="@0@"'.format(infer_compat_only.full_path()),
      ]),
    suite : 'cpu', env : test_env, protocol : 'tap',
    depends : [infer_parser_fixture, infer_parser_hidden, infer_parser_noabi, infer_parser_badabi,
      infer_parser_depabi, infer_compat_only])

  # The element: properties and config overrides (cpu), then the scale2 model and the fixture parser (gpu), and
  # secondary mode (gpu, its own entry; fixeddet too). It links rdsinfer-core only for the config key table (no GTypes
  # in it) and finds the plugin's test hooks with GModule. Programs are compiled into the build directory
  # (element-infer/).
  element_infer_exe = executable('element_infer', 'check' / 'element_infer.c',
    dependencies : test_deps + [rdsinfer_core_dep, gst_app_dep, gst_video_dep, dependency('gmodule-2.0'),
      cc.find_library('m', required : false)],
    link_language : 'cpp',
    c_args : [
      '-DRDS_TEST_MODELS="@0@"'.format(meson.current_source_dir() / 'models'),
      '-DRDS_TEST_BUILD_DIR="@0@"'.format(meson.current_build_dir()),
      '-DRDS_TEST_PARSER_FIXTURE="@0@"'.format(infer_parser_fixture.full_path()),
    ])
  test('element_infer_cpu', element_infer_exe, args : ['-p', '/cpu/infer'],
    suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
  test('element_infer', element_infer_exe, args : ['-p', '/gpu/infer'],
    suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 300,
    depends : rds_plugins + [infer_parser_fixture])
  test('element_infer_secondary', element_infer_exe, args : ['-p', '/gpu/infer-secondary'],
    suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 300,
    depends : rds_plugins + [infer_parser_fixture])

  # rdsinfer end to end with YOLO11n: detections on a street photo against Ultralytics, batch 4 against batch 1, a
  # partial batch with dynamic-batch on and off (it builds the batch-2 program too), and YOLO11n-cls in secondary mode
  # (rds-test2's classifier config) on the photo's vehicles (pipeline_infer; skipped until tests/models/fetch-yolo11n.sh
  # and fetch-yolo11n-cls.sh have run), and the four-source soak (its own entry, pipeline_infer_soak, about 4 min, also
  # in the soak suite: `--no-suite soak` leaves it out; with scale2 when YOLO11n isn't fetched, so the leak check always
  # runs). The YOLO11n programs are cached in the build directory next to infer_engine's; a first compile takes about a
  # minute at batch 1 and more at batch 4, so the timeouts are generous. Never in parallel: one compile or soak at a
  # time.
  pipeline_infer_exe = executable('pipeline_infer', 'check' / 'pipeline_infer.c',
    dependencies : pipeline_deps + [json_glib_dep, dependency('gmodule-2.0')],
    c_args : [
      '-DRDS_TEST_MODELS="@0@"'.format(meson.current_source_dir() / 'models'),
      '-DRDS_TEST_SAMPLES="@0@"'.format(meson.project_source_root() / 'samples'),
      '-DRDS_TEST_CACHE_MODELS="@0@"'.format(meson.project_source_root() / '.cache' / 'models'),
      '-DRDS_TEST_BUILD_DIR="@0@"'.format(meson.current_build_dir()),
    ])
  test('pipeline_infer', pipeline_infer_exe, args : ['-p', '/gpu/infer-yolo'],
    suite : ['gpu', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 900,
    depends : rds_plugins)
  test('pipeline_infer_soak', pipeline_infer_exe, args : ['-p', '/gpu/infer-soak'],
    suite : ['gpu', 'soak', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1800,
    depends : rds_plugins)
endif

if rds_tracker_enabled
  # The core's sources, ';'-separated: tracker_replay checks the IDs pipeline_tracker saved against their hash, so
  # only a change to the tracking code (not a rebuild with other flags) makes the replay skip.
  rdstracker_core_files = []
  foreach f : rdstracker_core_hashed
    rdstracker_core_files += f.full_path()
  endforeach
  rdstracker_core_files = ';'.join(rdstracker_core_files)
  # The config parser on its own, against the corpus in check/tracker-configs; it also tests the shared YAML reader's
  # handling of the OpenCV-style "%YAML:1.0" line, and checks that docs/elements/rdstracker-config.md lists every
  # config key as the key table does. It uses no GStreamer, so it gets the environment without plugin paths.
  test('tracker_config', executable('tracker_config', 'check' / 'tracker_config.c',
      dependencies : [rdstracker_core_dep],
      c_args : [
        '-DRDS_TRACKER_CONFIGS="@0@"'.format(meson.current_source_dir() / 'check' / 'tracker-configs'),
        '-DRDS_CONFIG_DOC="@0@"'.format(meson.project_source_root() / 'docs' / 'elements' / 'rdstracker-config.md'),
      ]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  # The tracking core on scripted sequences (life cycle, IDs, IOU and NvSORT association, reset modes); prints a
  # 4 x 50 x 1000 timing for both.
  test('tracker_core', executable('tracker_core', 'check' / 'tracker_core.c',
      dependencies : [rdstracker_core_dep, cc.find_library('m', required : false)]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  # The Kalman filter against a reference written in the test.
  test('tracker_kf', executable('tracker_kf', 'check' / 'tracker_kf.c',
      dependencies : [rdstracker_core_dep, cc.find_library('m', required : false)]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap')
  # The element: registration, properties, and tracking on scripted system-memory batches (write-back, created and
  # removed objects, events, start errors, a seeded random run; cpu).
  element_tracker_exe = executable('element_tracker', 'check' / 'element_tracker.c',
    dependencies : test_deps,
    c_args : ['-DRDS_TRACKER_CONFIGS="@0@"'.format(meson.current_source_dir() / 'check' / 'tracker-configs')])
  test('element_tracker_cpu', element_tracker_exe, args : ['-p', '/cpu/tracker'],
    suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
  # The tracking core replaying the street clip's detections that pipeline_tracker saves (skipped until it has run)
  # against the element's IDs, and a scripted scene with known identities, both with the sample configs. With
  # RDS_TRACKER_GRID=1 it also runs the parameter grid the sample configs were tuned with.
  test('tracker_replay', executable('tracker_replay', 'check' / 'tracker_replay.c',
      dependencies : [rdstracker_core_dep, cc.find_library('m', required : false)],
      c_args : [
        '-DRDS_TEST_SAMPLES="@0@"'.format(meson.project_source_root() / 'samples'),
        '-DRDS_TEST_BUILD_DIR="@0@"'.format(meson.current_build_dir()),
        '-DRDS_TEST_TRACKER_CORE="@0@"'.format(rdstracker_core_files),
      ]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap', timeout : 300)
endif

# The rdsanalytics config parser on its own (temporary key files), with the key table and its rows in
# docs/elements/rdsanalytics-config.md. It uses no GStreamer, so it gets the environment without plugin paths.
test('analytics_config', executable('analytics_config', 'check' / 'analytics_config.c',
    dependencies : [rdsanalytics_core_dep],
    c_args : ['-DRDS_CONFIG_DOC="@0@"'.format(
      meson.project_source_root() / 'docs' / 'elements' / 'rdsanalytics-config.md')]),
  suite : 'cpu', env : internal_test_env, protocol : 'tap')
# The analytics core on scripted objects: rule scaling, the reference point and the inside test (with DeepStream
# 8.0's observed results on the same boxes), ROI filtering, overcrowding and the object counts.
test('analytics_core', executable('analytics_core', 'check' / 'analytics_core.c',
    dependencies : [rdsanalytics_core_dep]),
  suite : 'cpu', env : internal_test_env, protocol : 'tap')
# The analytics overlays (osd-mode, display-obj-cnt): the display meta and object text built from the core's result
# on scripted frames, field by field against DeepStream 8.0's dumps. Links the shared libgstrds, loads no plugin.
test('analytics_draw', executable('analytics_draw', 'check' / 'analytics_draw.c',
    dependencies : [rdsanalytics_draw_dep, gst_dep]),
  suite : 'cpu', env : test_env, protocol : 'tap')
# The analytics metas (libgstrds-analytics) through their C API: attach, read back, deep copies, release (leaks and
# double frees show under ASan).
test('analytics_meta', executable('analytics_meta', 'check' / 'analytics_meta.c',
    dependencies : [rds_analytics_dep]),
  suite : 'cpu', env : test_env, protocol : 'tap')
# DeepStream-style C++ reading the metas through the compat names; it includes only rds/rds_compat.h and
# rds/rds-analytics-meta.h.
test('analytics_meta_compat', executable('analytics_meta_compat', 'check' / 'analytics_meta_compat.cpp',
    dependencies : [rds_analytics_dep]),
  suite : 'cpu', env : test_env, protocol : 'tap')

# rdsanalytics: registration, properties and start errors (cpu); scripted object meta on device-memory batches shaped
# as rdsstreammux makes them: pass-through, the metas, pad_index, reload, stream events, partial batches (gpu).
element_analytics_exe = executable('element_analytics', 'check' / 'element_analytics.c',
  dependencies : test_deps + [rds_analytics_dep])
test('element_analytics_cpu', element_analytics_exe, args : ['-p', '/cpu/analytics'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_analytics', element_analytics_exe, args : ['-p', '/gpu/analytics'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)

if rds_tracker_enabled and rds_infer_enabled
  # rdstracker end to end on a public street clip with YOLO11n (pipeline_tracker; skipped until
  # tests/models/fetch-tracker-clip.sh and fetch-yolo11n.sh have run), and the four-source soak (its own entry,
  # pipeline_tracker_soak, also in the soak suite; with scale2 and scripted objects without YOLO11n, and a generated
  # clip without the street clip, so the leak check always runs). The YOLO11n programs are shared with infer_engine
  # and pipeline_infer. Never in parallel: one compile or soak at a time.
  # It links rdstracker-core for the config parser only (no GTypes in it), and records the hash of the core's sources
  # with the detections it saves, for tracker_replay.
  pipeline_tracker_exe = executable('pipeline_tracker', 'check' / 'pipeline_tracker.c',
    dependencies : pipeline_deps + [rdstracker_core_dep],
    c_args : [
      '-DRDS_TEST_MODELS="@0@"'.format(meson.current_source_dir() / 'models'),
      '-DRDS_TEST_CACHE_MODELS="@0@"'.format(meson.project_source_root() / '.cache' / 'models'),
      '-DRDS_TEST_CACHE_MEDIA="@0@"'.format(meson.project_source_root() / '.cache' / 'media'),
      '-DRDS_TEST_SAMPLES="@0@"'.format(meson.project_source_root() / 'samples'),
      '-DRDS_TEST_BUILD_DIR="@0@"'.format(meson.current_build_dir()),
      '-DRDS_TEST_TRACKER_CORE="@0@"'.format(rdstracker_core_files),
    ])
  # two runs of up to 600 s each (a first YOLO11n compile in the first)
  test('pipeline_tracker', pipeline_tracker_exe, args : ['-p', '/gpu/tracker-yolo'],
    suite : ['gpu', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1500,
    depends : rds_plugins)
  test('pipeline_tracker_soak', pipeline_tracker_exe, args : ['-p', '/gpu/tracker-soak'],
    suite : ['gpu', 'soak', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1800,
    depends : rds_plugins)

  # rdsanalytics end to end on the street clip with YOLO11n, NvSORT and the rds-test3 sample's analytics config (and
  # rdsosd drawing osd-mode 2, when built): a frame meta on every frame, people in the ROI, crossings, a cumulative
  # count that never decreases, the same totals on two runs (pipeline_analytics); and the four-source soak (its own
  # entry, pipeline_analytics_soak, also in the soak suite: host and GPU memory, and the histories bounded by
  # eviction, read with the plugin's test hook). Both skip until tests/models/fetch-tracker-clip.sh and
  # fetch-yolo11n.sh have run. The YOLO11n programs are shared with the other YOLO11n tests. Never in parallel.
  pipeline_analytics_exe = executable('pipeline_analytics', 'check' / 'pipeline_analytics.c',
    dependencies : pipeline_deps + [rds_analytics_dep, dependency('gmodule-2.0')],
    c_args : [
      '-DRDS_TEST_CACHE_MODELS="@0@"'.format(meson.project_source_root() / '.cache' / 'models'),
      '-DRDS_TEST_CACHE_MEDIA="@0@"'.format(meson.project_source_root() / '.cache' / 'media'),
      '-DRDS_TEST_SAMPLES="@0@"'.format(meson.project_source_root() / 'samples'),
      '-DRDS_TEST_BUILD_DIR="@0@"'.format(meson.current_build_dir()),
      '-DRDS_HAVE_OSD=@0@'.format(rds_osd_enabled ? 1 : 0),
    ])
  # two runs of about 40 s each, up to 500 s each with a first YOLO11n compile
  test('pipeline_analytics', pipeline_analytics_exe, args : ['-p', '/gpu/analytics-yolo'],
    suite : ['gpu', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1200,
    depends : rds_plugins)
  test('pipeline_analytics_soak', pipeline_analytics_exe, args : ['-p', '/gpu/analytics-soak'],
    suite : ['gpu', 'soak', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1800,
    depends : rds_plugins)
endif

if rds_osd_enabled
  # rdsosd's drawing core on host buffers (no GStreamer, no GPU); prints the draw time of a 720p frame.
  test('osd_draw', executable('osd_draw', 'check' / 'osd_draw.c', dependencies : [rdsosd_core_dep]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap', timeout : 120)
  # rdsosd's shared shapes (the coverage and blend the CPU path and the GPU kernel share) on host buffers.
  test('osd_shapes', executable('osd_shapes', 'check' / 'osd_shapes.c', dependencies : [rdsosd_core_dep]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap', timeout : 120)
  # rdsosd's draw planner (command order, tile binning, the text-mask cache and passes) on host buffers.
  test('osd_plan', executable('osd_plan', 'check' / 'osd_plan.c', dependencies : [rdsosd_core_dep]),
    suite : 'cpu', env : internal_test_env, protocol : 'tap', timeout : 120)
  # rdsosd's GPU drawing against the CPU path, byte for byte; prints the draw time of a 720p frame and a 1080p batch.
  test('osd_gpu', executable('osd_gpu', 'check' / 'osd_gpu.c', dependencies : [rdsosd_gpu_dep, gst_dep]),
    suite : 'gpu', env : internal_test_env, protocol : 'tap', is_parallel : false, timeout : 300)
  # rdsosd: properties, no GPU (cpu); drawing on memory:RDS batches and demuxed views in both process modes, the same
  # bytes in each, GPU errors (gpu; the test hooks are looked up in the plugin with GModule).
  element_osd_exe = executable('element_osd', 'check' / 'element_osd.c',
    dependencies : test_deps + [dependency('gmodule-2.0')])
  test('element_osd_cpu', element_osd_exe, args : ['-p', '/cpu/osd-element'],
    suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
  test('element_osd', element_osd_exe, args : ['-p', '/gpu/osd-element'],
    suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)
  # the first GPU draw of a fresh process, on an owned buffer and on a view
  foreach first : ['buffer', 'view']
    test('element_osd_first_' + first, element_osd_exe, args : ['-p', '/gpu/osd-first-draw/' + first],
      suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, depends : rds_plugins)
  endforeach
endif

if rds_osd_enabled and rds_tracker_enabled and rds_infer_enabled
  # rdsmultistreamtiler and rdsosd end to end as rds-test3 runs them: four copies of the street clip, YOLO11n, NvSORT,
  # the 2x2 tiler and rdsosd (pipeline_osd: merged meta, drawn boxes, frame rate, with rdsosd on the GPU and on the
  # CPU), and the soak (pipeline_osd_soak, 4068 batches of 4 with a new label on every object of every batch, also in
  # the soak suite). Both skip until tests/models/fetch-tracker-clip.sh and fetch-yolo11n.sh have run. The YOLO11n
  # programs are shared with infer_engine, pipeline_infer and pipeline_tracker (a first batch-4 compile takes
  # minutes). Never in parallel: one compile or soak at a time.
  osd_pipeline_args = [
    '-DRDS_TEST_CACHE_MODELS="@0@"'.format(meson.project_source_root() / '.cache' / 'models'),
    '-DRDS_TEST_CACHE_MEDIA="@0@"'.format(meson.project_source_root() / '.cache' / 'media'),
    '-DRDS_TEST_SAMPLES="@0@"'.format(meson.project_source_root() / 'samples'),
    '-DRDS_TEST_BUILD_DIR="@0@"'.format(meson.current_build_dir()),
  ]
  test('pipeline_osd', executable('pipeline_osd', 'check' / 'pipeline_osd.c', dependencies : pipeline_deps,
      c_args : osd_pipeline_args),
    suite : ['gpu', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1200,
    depends : rds_plugins)
  test('pipeline_osd_soak', executable('pipeline_osd_soak', 'check' / 'pipeline_osd_soak.c',
      dependencies : pipeline_deps, c_args : osd_pipeline_args),
    suite : ['gpu', 'soak', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1800,
    depends : rds_plugins)
endif

if rds_osd_enabled and rds_tracker_enabled and rds_infer_enabled
  # The rds-test2 pipeline soak with the sample's configs: four looped copies of the street clip, YOLO11n, NvSORT,
  # YOLO11n-cls on the vehicles, the tiler and rdsosd (3 loops, 4068 batches of 4, also under ASan). GPU memory may not
  # move by 1 MiB after the warm-up nor host memory grow by 3 MiB (rdsosd's text caches fill up over the run: the test's
  # comment has the numbers), and the classifier's per-object cache stays bounded
  # (the rds_infer_test_get_cache_size hook). In the soak suite only; skips without the clip, YOLO11n or YOLO11n-cls.
  # The programs are shared with the other YOLO11n tests (a first batch-16 classifier compile takes minutes).
  test('rds_test2_soak', executable('pipeline_test2_soak', 'check' / 'pipeline_test2_soak.c',
      dependencies : pipeline_deps + [dependency('gmodule-2.0')], c_args : osd_pipeline_args),
    suite : ['gpu', 'soak', 'yolo'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 1800,
    depends : rds_plugins)
endif

# rdsmultistreamtiler: properties and pads (cpu); tiling device batches with scripted meta (gpu).
element_tiler_exe = executable('element_tiler', 'check' / 'element_tiler.c', dependencies : test_deps)
test('element_tiler_cpu', element_tiler_exe, args : ['-p', '/cpu/tiler'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_tiler', element_tiler_exe, args : ['-p', '/gpu/tiler'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 180, depends : rds_plugins)

# rdslogger: properties and the **PERF lines on scripted batches, driven by the harness's test clock (cpu).
test('element_logger', executable('element_logger', 'check' / 'element_logger.c', dependencies : test_deps),
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)

# docs/compat-matrix.md has a status-table row for every property of each element in rds-element-pages.h (optional
# ones when built), none for a property it lacks, and a link to the element's page.
test('element_compat_matrix', executable('element_compat_matrix', 'check' / 'element_compat_matrix.c',
    dependencies : test_deps,
    c_args : ['-DRDS_HAVE_OSD=@0@'.format(rds_osd_enabled ? 1 : 0),
      '-DRDS_HAVE_INFER=@0@'.format(rds_infer_enabled ? 1 : 0),
      '-DRDS_HAVE_TRACKER=@0@'.format(rds_tracker_enabled ? 1 : 0),
      '-DRDS_COMPAT_MATRIX="@0@"'.format(meson.project_source_root() / 'docs' / 'compat-matrix.md')]),
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)

# docs/elements/<page>.md: each listed factory's page has a row per property (type and default as in the class), per
# pad template and per signal; relative links in docs/, README.md and AGENTS.md resolve.
test('element_docs', executable('element_docs', 'check' / 'element_docs.c',
    dependencies : test_deps,
    c_args : ['-DRDS_HAVE_OSD=@0@'.format(rds_osd_enabled ? 1 : 0),
      '-DRDS_HAVE_INFER=@0@'.format(rds_infer_enabled ? 1 : 0),
      '-DRDS_HAVE_TRACKER=@0@'.format(rds_tracker_enabled ? 1 : 0),
      '-DRDS_DOCS_ELEMENTS="@0@"'.format(meson.project_source_root() / 'docs' / 'elements'),
      '-DRDS_DOCS="@0@"'.format(meson.project_source_root() / 'docs'),
      '-DRDS_SOURCE_ROOT="@0@"'.format(meson.project_source_root())]),
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)

# rdsh264enc / rdsh265enc property mapping and QP string parsers, on their own (GLib only, no GStreamer).
test('enc_props', executable('enc_props', 'check' / 'enc_props.c', dependencies : [rdsenc_props_dep]),
  suite : 'cpu', env : internal_test_env, protocol : 'tap')

# rdsh264enc / rdsh265enc Annex-B helpers and the test NAL walker: filler stripping, the timestamp shift, the H.265
# SPS window fix on captured SPSs, the level strings and the level rewrite on captured SPSs and VPSs, every helper on
# every prefix of those and on fixed-seed random buffers (no crash, no read out of bounds under ASan) (cpu); the walker
# on VA-encoded streams, filler in a real CBR stream, VA's measured shift and an encode -> fix -> decode round trip
# (gpu, skipped without the VA encoders). No plugin of ours.
enc_nal_exe = executable('enc_nal', 'check' / 'enc_nal.c',
  dependencies : [rdsenc_gst_dep, gst_app_dep, gst_video_dep])
test('enc_nal_cpu', enc_nal_exe, args : ['-p', '/cpu/enc-nal'],
  suite : 'cpu', env : test_env, protocol : 'tap')
test('enc_nal', enc_nal_exe, args : ['-p', '/gpu/enc-nal'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120)

# rdsh264enc / rdsh265enc caps decisions on plain caps: the preferred profile, Baseline + B frames, the level check
# and verdict, VA's size range.
test('enc_caps', executable('enc_caps', 'check' / 'enc_caps.c', dependencies : [rdsenc_gst_dep]),
  suite : 'cpu', env : test_env, protocol : 'tap')

# rdsh264enc / rdsh265enc key-frame requests: the next frame into the queue, buffer lists, several on one frame,
# flushes, clear.
test('enc_keyunits', executable('enc_keyunits', 'check' / 'enc_keyunits.c', dependencies : [rdsenc_gst_dep]),
  suite : 'cpu', env : test_env, protocol : 'tap')

# rdsh264enc / rdsh265enc: registration, pads, DeepStream 8.0's properties and enums, no-op warnings, QP strings, the
# inner chain, a missing VA encoder, the unsupported profiles, the VA properties a start sets, the preferred profile
# and the input size check (cpu); encodes through the bins: GOPs, profiles, levels (a downstream one written into the
# stream, also over a renegotiation), rates, B frames, no filler, the H.265 size, input timestamps, copy-meta, input
# memory, VA's plain input and own thread, latency, batches, DELTA_UNIT, a frame-rate change, forced key frames, a
# resolution change, size limits, odd sizes and a restart at another size (gpu, skipped without the VA encoders).
element_enc_exe = executable('element_enc', 'check' / 'element_enc.c',
  dependencies : test_deps + [gst_app_dep, gst_video_dep])
test('element_enc_cpu', element_enc_exe, args : ['-p', '/cpu/enc'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
# The subtests that reconfigure the VA encoder hit GStreamer 1.28's vah26xenc GstCaps leak, which LeakSanitizer can
# only match by GStreamer's caps functions: in ASan builds they run as element_enc_reconfig, with
# lsan-va-reconfig.supp, and element_enc skips them, so a GstCaps leak of ours in the others is still caught. A new
# subtest that changes the frame rate, the size, the bitrate or the profile while playing goes in this list.
element_enc_reconfig = []
foreach t : ['live-bitrate', 'framerate-change', 'resize', 'resize-back', 'resize-plain', 'level-renegotiation',
    'b-frames-mid-run']
  element_enc_reconfig += ['/gpu/enc/@0@-h264'.format(t), '/gpu/enc/@0@-h265'.format(t)]
endforeach
element_enc_args = ['-p', '/gpu/enc']
if asan
  foreach t : element_enc_reconfig
    element_enc_args += ['-s', t]
  endforeach
endif
test('element_enc', element_enc_exe, args : element_enc_args,
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 300, depends : rds_plugins)
if asan
  lsan_va_reconfig_supp = configure_file(input : 'lsan-va-reconfig.supp.in', output : 'lsan-va-reconfig.supp',
    configuration : {'LSAN_SUPP' : fs.read('lsan.supp').strip()})
  element_enc_reconfig_args = []
  foreach t : element_enc_reconfig
    element_enc_reconfig_args += ['-p', t]
  endforeach
  # Not TAP: GLib prints a plan per -p path, which isn't valid TAP.
  test('element_enc_reconfig', element_enc_exe, args : element_enc_reconfig_args,
    suite : 'gpu', is_parallel : false, timeout : 300, depends : rds_plugins,
    env : environment(common_test_env + {
      'LSAN_OPTIONS' : 'suppressions=@0@:print_suppressions=0'.format(lsan_va_reconfig_supp.full_path()),
      'GST_PLUGIN_PATH_1_0' : meson.project_build_root() / 'gst',
      'GST_REGISTRY_1_0' : meson.current_build_dir() / 'registry.bin',
    }))
endif

# rdsh264enc / rdsh265enc in pipelines: a round trip per codec through rdsvideodec (frame count, PTS and every frame's
# PSNR against the source), two sources through rdsstreammux and rdsstreamdemux into one encoder each (gpu); and (its
# own entry, pipeline_enc_soak, also in the soak suite) 3000 1080p frames per codec with the host and GPU memory
# check, and the fps against RDS_TEST_ENC_MIN_FPS when it is set in the environment (unset: reported only). All skip
# without the VA encoders.
pipeline_enc_exe = executable('pipeline_enc', 'check' / 'pipeline_enc.c', dependencies : pipeline_deps)
test('pipeline_enc', pipeline_enc_exe, args : ['-p', '/gpu/enc-pipeline'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 300, depends : rds_plugins)
test('pipeline_enc_soak', pipeline_enc_exe, args : ['-p', '/gpu/enc-soak'],
  suite : ['gpu', 'soak'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 600, depends : rds_plugins)

# rdsvideosink: properties, forwarding and start errors (cpu); RDS frames into the inner sink, batched input (gpu).
element_videosink_exe = executable('element_videosink', 'check' / 'element_videosink.c',
  dependencies : test_deps + [gst_video_dep])
test('element_videosink_cpu', element_videosink_exe, args : ['-p', '/cpu/videosink'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_videosink', element_videosink_exe, args : ['-p', '/gpu/videosink'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)

# rdsurisrcbin: factory, properties, no-op warnings, the nvurisrcbin remap, the settings checked at start, RTSP state
# changes, protocols and an undecodable codec (cpu); decoding file URIs, file-loop and drop-frame-interval, RTSP
# streams from the test server (gpu); element_urisrcbin_reconnect below runs the reconnection tests.
element_urisrcbin_exe = executable('element_urisrcbin', 'check' / 'element_urisrcbin.c',
  dependencies : test_deps + [gst_app_dep, gst_video_dep, rtsp_test_server_dep])
test('element_urisrcbin_cpu', element_urisrcbin_exe, args : ['-p', '/cpu/urisrcbin'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_urisrcbin', element_urisrcbin_exe, args : ['-p', '/gpu/urisrcbin'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 240, depends : rds_plugins)
# RTSP reconnection through the test server's fault relay, size and codec changes, and state cycles (gpu)
test('element_urisrcbin_reconnect', element_urisrcbin_exe, args : ['-p', '/gpu/urisrcbin-reconnect'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 480, depends : rds_plugins)

# The RTSP test server and its TCP fault relay (tools/rds-rtsp-serve), which the rdsurisrcbin stream tests build on:
# playback through the relay and direct, H.265 and JPEG, freeze, cut, refuse, a stream changed between sessions, the
# session count, and freeing with clients connected (gpu; skips without the VA encoder or gst-rtsp-server).
test('rtsp_test_server', executable('rtsp_test_server', 'check' / 'rtsp_test_server.c',
    dependencies : [gst_dep, rtsp_test_server_dep]),
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 180)

element_streamdemux_exe = executable('element_streamdemux', 'check' / 'element_streamdemux.c',
  dependencies : test_deps + [gst_app_dep, gst_video_dep, cc.find_library('m', required : false)])
test('element_streamdemux_cpu', element_streamdemux_exe, args : ['-p', '/cpu/demux'],
  suite : 'cpu', env : test_env, protocol : 'tap', depends : rds_plugins)
test('element_streamdemux', element_streamdemux_exe, args : ['-p', '/gpu/demux'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)

# Decode + convert integration: autoplugging, end to end against vah264dec + the CPU reference, and the soak.
# The soak (3000 1280x720 frames, leak check) is its own test entry, `meson test -C build pipeline_soak`; it takes
# about 9 s (also under ASan), so it stays in the gpu suite.
pipeline_exe = executable('pipeline_decode_convert', 'check' / 'pipeline_decode_convert.c',
  dependencies : pipeline_deps)
test('pipeline_decode_convert', pipeline_exe, args : ['-p', '/gpu/pipeline'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 120, depends : rds_plugins)
test('pipeline_soak', pipeline_exe, args : ['-p', '/gpu/soak'],
  suite : ['gpu', 'soak'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 300, depends : rds_plugins)

# Multi-source mux/demux integration: mixed sources against the CPU reference, a stalled source, dynamic sources,
# and (its own entry, `pipeline_mux_soak`) four looped 720p sources with the leak check.
pipeline_mux_exe = executable('pipeline_mux', 'check' / 'pipeline_mux.c', dependencies : pipeline_deps)
test('pipeline_mux', pipeline_mux_exe, args : ['-p', '/gpu/mux-pipeline'],
  suite : 'gpu', env : test_env, protocol : 'tap', is_parallel : false, timeout : 180, depends : rds_plugins)
test('pipeline_mux_soak', pipeline_mux_exe, args : ['-p', '/gpu/mux-soak'],
  suite : ['gpu', 'soak'], env : test_env, protocol : 'tap', is_parallel : false, timeout : 300, depends : rds_plugins)

# rds-compile on the scale2 model (gpu; skips without a device, and without rdsinfer), then rdsinfer in
# gst-launch-1.0 loading what it built (not in ASan builds: the uninstrumented gst-launch-1.0 can't load sanitized
# plugins). The kernel caches live in the build directory, as for infer_engine.
gst_launch = find_program('gst-launch-1.0', required : false)
rds_compile_path = ''
rds_compile_depends = rds_plugins
if rds_infer_enabled
  rds_compile_path = rds_compile_exe.full_path()
  rds_compile_depends += rds_compile_exe
endif
rds_compile_args = [rds_compile_path, gst_launch.found() and not asan ? gst_launch.full_path() : '',
  meson.current_source_dir() / 'models' / 'scale2.onnx', meson.current_build_dir(),
  meson.current_source_dir() / 'models' / 'scale2-b4.onnx']
test('rds_compile', find_program('tools/rds_compile.sh'), args : rds_compile_args,
  suite : 'gpu', is_parallel : false, timeout : 300,
  env : environment(common_test_env + {
    'GST_PLUGIN_PATH_1_0' : meson.project_build_root() / 'gst',
    'GST_REGISTRY_1_0' : meson.current_build_dir() / 'registry.bin',
    'MIOPEN_USER_DB_PATH' : meson.current_build_dir() / 'miopen',
    'MIOPEN_CUSTOM_CACHE_DIR' : meson.current_build_dir() / 'miopen',
    'AMD_COMGR_CACHE_DIR' : meson.current_build_dir() / 'comgr',
  }),
  depends : rds_compile_depends)

# rds-rtsp-serve: options, 30 frames through its relay with gst-launch-1.0, a scheduled cut, SIGTERM (gpu; skips without
# gst-rtsp-server or the VA encoder). No plugin paths and a registry of its own: under ASan the uninstrumented
# gst-launch-1.0 must never scan our sanitized plugins in-process.
rds_rtsp_serve_path = ''
rds_rtsp_serve_depends = []
if gst_rtsp_server_dep.found()
  rds_rtsp_serve_path = rds_rtsp_serve_exe.full_path()
  rds_rtsp_serve_depends += rds_rtsp_serve_exe
endif
test('rds_rtsp_serve', find_program('tools/rds_rtsp_serve.sh'),
  args : [rds_rtsp_serve_path, gst_launch.found() ? gst_launch.full_path() : '', meson.current_build_dir()],
  suite : 'gpu', is_parallel : false, timeout : 120,
  env : environment(common_test_env + {
    'GST_PLUGIN_PATH_1_0' : '',
    'GST_REGISTRY_1_0' : meson.current_build_dir() / 'registry-rtsp-serve.bin',
  }),
  depends : rds_rtsp_serve_depends)

# The dry run checks the compat mapping, the default PGIE config, --tracker-config and --analytics-config;
# gst-inspect-1.0 (when found) checks that the mapped decoder, converter, tiler, analytics and display sink (and
# rdsinfer, rdstracker and rdsosd, when built) resolve to real elements from the build tree. Not in ASan builds: the uninstrumented gst-inspect-1.0 can't load sanitized plugins in-process
# (plugin_load covers loading there).
gst_inspect = find_program('gst-inspect-1.0', required : false)
test('rds_test3_dry_run',
  find_program('samples/rds_test3_dry_run.sh'),
  args : [rds_test3_exe, gst_inspect.found() and not asan ? gst_inspect.full_path() : '',
    rds_infer_enabled ? 'infer' : '', rds_tracker_enabled ? 'tracker' : '', rds_osd_enabled ? 'osd' : ''],
  suite : 'cpu', env : test_env, depends : rds_plugins)

# rds-test3 end to end on four copies of the street clip with YOLO11n and the NvSORT tracker, --no-display (gpu; skips
# without a device, rdsinfer, rdstracker, rdsosd, YOLO11n or the clip). Never in parallel with the other YOLO11n tests; the
# first run compiles the batch-4 program.
test('rds_test3_run',
  find_program('samples/rds_test3_run.sh'),
  args : [rds_test3_exe, meson.project_source_root(), meson.current_build_dir(),
    rds_infer_enabled ? 'infer' : '', rds_tracker_enabled ? 'tracker' : '', rds_osd_enabled ? 'osd' : ''],
  suite : ['gpu', 'yolo'], env : test_env, is_parallel : false, timeout : 900, depends : rds_plugins)

# rds-test3 --analytics-config end to end on two copies of the street clip: the sample's analytics config, its ROI and
# line counts on the count lines, the same for both sources (gpu; skips as rds_test3_run does). About 75 s; never in
# parallel with the other YOLO11n tests (the first run compiles the batch-2 program).
test('rds_test3_analytics',
  find_program('samples/rds_test3_analytics.sh'),
  args : [rds_test3_exe, meson.project_source_root(), meson.current_build_dir(),
    rds_infer_enabled ? 'infer' : '', rds_tracker_enabled ? 'tracker' : '', rds_osd_enabled ? 'osd' : ''],
  suite : ['gpu', 'yolo'], env : test_env, is_parallel : false, timeout : 900, depends : rds_plugins)

# rds-test3 --output end to end on the street clip: H.264 into an .mp4 and H.265 into an .mkv, then an .mp4 stopped by
# SIGINT; each file's container, codec, duration and decoded frame count; then an .mkv stopped by two SIGINTs (exit
# status 130, the file not finished) (gpu; skips as rds_test3_run does, and without the VA encoders). About 2 min;
# never in parallel with the other YOLO11n tests.
test('rds_test3_output',
  find_program('samples/rds_test3_output.sh'),
  args : [rds_test3_exe, meson.project_source_root(), meson.current_build_dir(),
    rds_infer_enabled ? 'infer' : '', rds_tracker_enabled ? 'tracker' : '', rds_osd_enabled ? 'osd' : ''],
  suite : ['gpu', 'yolo'], env : test_env, is_parallel : false, timeout : 900, depends : rds_plugins)

# rds-test2's dry run: the compat mapping (the two nvinfer, the tracker), the default configs and their options;
# gst-inspect-1.0 as for rds-test3.
test('rds_test2_dry_run',
  find_program('samples/rds_test2_dry_run.sh'),
  args : [rds_test2_exe, gst_inspect.found() and not asan ? gst_inspect.full_path() : '',
    rds_infer_enabled ? 'infer' : '', rds_tracker_enabled ? 'tracker' : '', rds_osd_enabled ? 'osd' : ''],
  suite : 'cpu', env : test_env, depends : rds_plugins)

# rds-test2 end to end with its default configs on four copies of the street clip: YOLO11n, NvSORT, YOLO11n-cls on the
# vehicles, --no-display (gpu; skips without a device, rdsinfer, rdstracker, rdsosd, either model or the clip), then
# one source stopped by two SIGINTs (exit status 130). The programs are cached next to the models, as the sample does;
# the first run compiles the classifier's batch-16 program. Never in parallel with the other YOLO11n tests.
test('rds_test2_yolo',
  find_program('samples/rds_test2_run.sh'),
  args : [rds_test2_exe, meson.project_source_root(), meson.current_build_dir(),
    rds_infer_enabled ? 'infer' : '', rds_tracker_enabled ? 'tracker' : '', rds_osd_enabled ? 'osd' : ''],
  suite : ['gpu', 'yolo'], env : test_env, is_parallel : false, timeout : 1200, depends : rds_plugins)

# rds-test3 on RTSP sources from rds-rtsp-serve: a cut and a reconnection, a source that never connects, and a clean
# EOS on SIGINT, with the committed scale2 model as the detector (gpu; skips without a device, rdsinfer, rdsosd,
# gst-rtsp-server or the VA encoder).
test('rds_test3_rtsp',
  find_program('samples/rds_test3_rtsp.sh'),
  args : [rds_test3_exe, rds_rtsp_serve_path, meson.project_source_root(), meson.current_build_dir(),
    rds_infer_enabled ? 'infer' : '', rds_osd_enabled ? 'osd' : ''],
  suite : 'gpu', env : test_env, is_parallel : false, timeout : 120, depends : [rds_plugins, rds_rtsp_serve_depends])

# The RTSP soak, manual: in the soak suite only, and it skips unless DURATION is set, so neither `--suite gpu` nor a
# plain `meson test` runs it. rds-test3 on four rds-rtsp-serve streams through their relays, with a seeded random
# schedule of cuts and freezes, for DURATION seconds (1800 is the usual run; the script's header has the rest). Prints
# reconnections, frames per minute and RSS. Longer runs than the timeout need `-t`.
test('rds_test3_rtsp_soak',
  find_program('samples/rds_test3_rtsp_soak.sh'),
  args : [rds_test3_exe, rds_rtsp_serve_path, meson.project_source_root(), meson.current_build_dir(),
    rds_infer_enabled ? 'infer' : '', rds_osd_enabled ? 'osd' : '', asan ? 'asan' : ''],
  suite : 'soak', env : test_env, is_parallel : false, timeout : 2400,
  depends : [rds_plugins, rds_rtsp_serve_depends])
