/*
 * OBS Alpha Packer Plugin
 * Copyright (C) 2026 葵花fa (sunflowerfa)
 * https://github.com/sunflowerfa/alphaPacker
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * This plugin provides:
 * 1. Alpha Packer Filter - Simple filter to pack alpha channel
 * 2. Alpha Packer Source - Complete solution with source selection and recording
 *
 * The source packs RGB and Alpha channels into a single frame, stacked
 * along the short side (landscape: top-bottom, portrait: side-by-side),
 * and can record directly without third-party plugins.
 */

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>
#include <util/dstr.h>
#include <util/platform.h>
#include <media-io/video-io.h>
#include <media-io/video-frame.h>
#include <time.h>

/* Cross-platform atomic operations for volatile long flags.
 * Avoids <util/threading.h> which pulls in pthread.h (unavailable on Windows CI). */
#ifdef _WIN32
#include <intrin.h>
#define ap_atomic_set_long(ptr, val) _InterlockedExchange((ptr), (val))
#define ap_atomic_load_long(ptr)     _InterlockedCompareExchange((ptr), 0, 0)
#else
#define ap_atomic_set_long(ptr, val) __atomic_store_n((ptr), (val), __ATOMIC_SEQ_CST)
#define ap_atomic_load_long(ptr)     __atomic_load_n((ptr), __ATOMIC_SEQ_CST)
#endif

/* Cross-platform mutex for protecting g_recording_instance access
 * between the GPU render thread and UI thread. */
#ifdef _WIN32
#include <windows.h>
static CRITICAL_SECTION g_recording_mutex;
#define recording_mutex_init()    InitializeCriticalSection(&g_recording_mutex)
#define recording_mutex_destroy() DeleteCriticalSection(&g_recording_mutex)
#define recording_mutex_lock()    EnterCriticalSection(&g_recording_mutex)
#define recording_mutex_unlock()  LeaveCriticalSection(&g_recording_mutex)
#define recording_mutex_trylock() TryEnterCriticalSection(&g_recording_mutex)
#else
#include <pthread.h>
static pthread_mutex_t g_recording_mutex = PTHREAD_MUTEX_INITIALIZER;
#define recording_mutex_init()    (void)0
#define recording_mutex_destroy() pthread_mutex_destroy(&g_recording_mutex)
#define recording_mutex_lock()    pthread_mutex_lock(&g_recording_mutex)
#define recording_mutex_unlock()  pthread_mutex_unlock(&g_recording_mutex)
#define recording_mutex_trylock() (pthread_mutex_trylock(&g_recording_mutex) == 0)
#endif

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-alpha-packer", "en-US")

#define FILTER_ID "alpha_packer_filter"
#define SOURCE_ID "alpha_packer_source"

/* Forward declaration for Dock creation (implemented in C++) */
#ifdef ALPHA_PACKER_HAS_DOCK
extern void alpha_packer_create_dock(void);
#else
static inline void alpha_packer_create_dock(void) {}
#endif

/* ============================================================================
 * Settings Keys
 * ============================================================================ */

#define S_SOURCE        "source"
#define S_RECORD        "record"
#define S_RECORD_PATH   "record_path"
#define S_ENCODER       "encoder"
#define S_BITRATE       "bitrate"
#define S_CQP           "cqp"
#define S_RATE_CONTROL  "rate_control"
#define S_OUTPUT_SCALE  "output_scale"
#define S_FPS_MODE      "fps_mode"

/* (#4) Recording stats struct returned by alpha_packer_get_recording_stats() */
struct alpha_packer_recording_stats {
	uint64_t record_time_ns;
	int frames_dropped;
	int output_total_frames;
	uint64_t total_bytes;
	uint32_t skipped_frames;
	uint32_t video_total_frames;
};

/* ============================================================================
 * Packing layout
 * ============================================================================ */

/* 沿短边叠放：横屏/方形上下叠，竖屏左右并。
 * 竖屏若上下叠，1080x1920 会变成 1080x3840，超出大量硬件解码器的高度上限
 * （常见为 2160/2304/4096）；左右并后为 2160x1920，与横屏 4K 打包后同量级。
 * 方形保持上下叠，兼容旧版输出。 */
static inline bool packed_side_by_side(uint32_t width, uint32_t height)
{
	return height > width;
}

static void get_packed_size(uint32_t width, uint32_t height,
                            uint32_t *packed_width, uint32_t *packed_height)
{
	bool sbs = packed_side_by_side(width, height);
	*packed_width = sbs ? width * 2 : width;
	*packed_height = sbs ? height : height * 2;
}

/* 每帧按源尺寸设置布局 uniform；按名查找参数，开销可忽略，
 * 且不用给 filter/source/Dock 复用实例各自缓存参数句柄。 */
static void set_packing_layout(gs_effect_t *effect, uint32_t width,
                               uint32_t height)
{
	gs_eparam_t *param = gs_effect_get_param_by_name(effect, "side_by_side");
	if (param)
		gs_effect_set_float(param,
			packed_side_by_side(width, height) ? 1.0f : 0.0f);
}

/* ============================================================================
 * Alpha Packer Filter (original filter, kept for compatibility)
 * ============================================================================ */

struct alpha_packer_filter_data {
	obs_source_t *context;
	gs_effect_t *effect;
	gs_eparam_t *param_image;
	gs_eparam_t *param_multiplier;
	uint32_t width;
	uint32_t height;
};

static const char *alpha_filter_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("AlphaPacker.Filter.Name");
}

static void *alpha_filter_create(obs_data_t *settings, obs_source_t *context)
{
	struct alpha_packer_filter_data *filter = bzalloc(sizeof(*filter));
	char *effect_path = obs_module_file("alpha-packer.effect");

	filter->context = context;

	obs_enter_graphics();
	filter->effect = gs_effect_create_from_file(effect_path, NULL);
	obs_leave_graphics();

	bfree(effect_path);

	if (!filter->effect) {
		bfree(filter);
		return NULL;
	}

	filter->param_image = gs_effect_get_param_by_name(filter->effect, "image");
	filter->param_multiplier = gs_effect_get_param_by_name(filter->effect, "multiplier");

	UNUSED_PARAMETER(settings);
	return filter;
}

static void alpha_filter_destroy(void *data)
{
	struct alpha_packer_filter_data *filter = data;

	obs_enter_graphics();
	gs_effect_destroy(filter->effect);
	obs_leave_graphics();

	bfree(filter);
}

static void alpha_filter_tick(void *data, float seconds)
{
	struct alpha_packer_filter_data *filter = data;
	obs_source_t *target = obs_filter_get_target(filter->context);

	filter->width = 0;
	filter->height = 0;

	if (target) {
		filter->width = obs_source_get_base_width(target);
		filter->height = obs_source_get_base_height(target);
	}

	UNUSED_PARAMETER(seconds);
}

static void alpha_filter_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);

	struct alpha_packer_filter_data *filter = data;

	if (filter->width == 0 || filter->height == 0) {
		obs_source_skip_video_filter(filter->context);
		return;
	}

	obs_source_t *target = obs_filter_get_target(filter->context);
	if (!target) {
		obs_source_skip_video_filter(filter->context);
		return;
	}

	const enum gs_color_space preferred_spaces[] = {
		GS_CS_SRGB, GS_CS_SRGB_16F, GS_CS_709_EXTENDED,
	};

	const enum gs_color_space source_space = obs_source_get_color_space(
		target, OBS_COUNTOF(preferred_spaces), preferred_spaces);

	float multiplier = 1.0f;
	if (source_space == GS_CS_709_SCRGB)
		multiplier = obs_get_video_sdr_white_level() / 80.0f;

	const enum gs_color_format format = gs_get_format_from_space(source_space);
	uint32_t out_width, out_height;
	get_packed_size(filter->width, filter->height, &out_width, &out_height);

	if (obs_source_process_filter_begin_with_color_space(
			filter->context, format, source_space, OBS_NO_DIRECT_RENDERING)) {

		if (filter->param_multiplier)
			gs_effect_set_float(filter->param_multiplier, multiplier);
		set_packing_layout(filter->effect, filter->width, filter->height);

		gs_blend_state_push();
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);

		obs_source_process_filter_tech_end(
			filter->context, filter->effect, out_width, out_height, "Draw");

		gs_blend_state_pop();
	}
}

static uint32_t alpha_filter_width(void *data)
{
	struct alpha_packer_filter_data *filter = data;
	uint32_t w, h;
	get_packed_size(filter->width, filter->height, &w, &h);
	return w;
}

static uint32_t alpha_filter_height(void *data)
{
	struct alpha_packer_filter_data *filter = data;
	uint32_t w, h;
	get_packed_size(filter->width, filter->height, &w, &h);
	return h;
}

static enum gs_color_space alpha_filter_get_color_space(
	void *data, size_t count, const enum gs_color_space *preferred_spaces)
{
	const enum gs_color_space potential_spaces[] = {
		GS_CS_SRGB, GS_CS_SRGB_16F, GS_CS_709_EXTENDED,
	};

	struct alpha_packer_filter_data *filter = data;
	obs_source_t *target = obs_filter_get_target(filter->context);
	if (!target)
		return GS_CS_SRGB;

	const enum gs_color_space source_space = obs_source_get_color_space(
		target, OBS_COUNTOF(potential_spaces), potential_spaces);

	for (size_t i = 0; i < count; ++i) {
		if (preferred_spaces[i] == source_space)
			return source_space;
	}
	return source_space;
}

/* Filter: properties with usage info (#14) */
static obs_properties_t *alpha_filter_properties(void *data)
{
	UNUSED_PARAMETER(data);
	obs_properties_t *props = obs_properties_create();
	obs_properties_add_text(props, "info",
		obs_module_text("AlphaPacker.Filter.Info"),
		OBS_TEXT_INFO);
	return props;
}

static struct obs_source_info alpha_packer_filter = {
	.id = FILTER_ID,
	.type = OBS_SOURCE_TYPE_FILTER,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB,
	.get_name = alpha_filter_get_name,
	.create = alpha_filter_create,
	.destroy = alpha_filter_destroy,
	.get_properties = alpha_filter_properties,
	.video_tick = alpha_filter_tick,
	.video_render = alpha_filter_render,
	.get_width = alpha_filter_width,
	.get_height = alpha_filter_height,
	.video_get_color_space = alpha_filter_get_color_space,
};

/* ============================================================================
 * Alpha Packer Source (new complete solution)
 * ============================================================================ */

struct alpha_packer_source_data {
	obs_source_t *context;
	obs_source_t *target_source;
	gs_effect_t *effect;
	gs_eparam_t *param_image;
	gs_eparam_t *param_multiplier;

	/* Render target */
	gs_texrender_t *texrender;

	char *source_name;
	uint32_t width;
	uint32_t height;

	/* Re-entrancy guard: prevents recursive rendering when the target
	 * source is (or contains) a scene that includes this source. */
	bool rendering;

	/* Recording state - using obs_view for GPU-native encoding */
	obs_view_t *record_view;          /* Independent render view */
	obs_source_t *proxy_source;       /* Proxy source for view rendering */
	obs_output_t *output;
	obs_encoder_t *video_encoder;
	obs_encoder_t *audio_encoder;
	video_t *view_video;              /* Video output from view */
	volatile long recording;
	uint64_t record_start_time;

	/* Output dimensions (may be aligned for hardware encoders) */
	uint32_t output_width;
	uint32_t output_height;

	char *record_path;
	char *encoder_id;
	int bitrate;
	int cqp;
	int rate_control; /* 0=CBR, 1=VBR, 2=CQP */
	int output_scale; /* 0=100%, 1=75%, 2=50%, 3=Auto */
	int fps_mode;     /* 0=Auto, 1=30fps, 2=60fps */

	/* Target source render cache (#2: eliminates double rendering) */
	gs_texrender_t *cached_render;
	bool cache_valid;
	uint32_t cached_width;
	uint32_t cached_height;

	/* Resource ownership for Dock reuse (#2) */
	bool owns_effect;
};

/* Global recording instance for Dock control
 *
 * Threading model:
 *   g_recording_instance is created/destroyed only on the UI thread.
 *   g_stopping / g_output_stopped are set on signal threads, read on UI thread.
 *   Use os_atomic for these flags to ensure visibility across threads. */
static struct alpha_packer_source_data *g_recording_instance = NULL;
/* Active Source instance for render cache sharing between preview and recording */
static struct alpha_packer_source_data *g_active_source = NULL;
static volatile long g_stopping = false;
static volatile long g_output_stopped = false;

/* Output stop signal handler (called on OBS output thread) */
static void on_output_stop(void *data, calldata_t *cd)
{
	UNUSED_PARAMETER(cd);
	UNUSED_PARAMETER(data);
	ap_atomic_set_long(&g_output_stopped, true);
}

/* ============================================================================
 * Render helpers (#2: split into cache + draw for double-render elimination)
 * ============================================================================ */

/* Render target source to a texrender, returning the resulting texture.
 * This is the expensive operation (full source tree render). */
static gs_texture_t *render_target_to_texrender(
	obs_source_t *target_source,
	gs_texrender_t *texrender,
	uint32_t base_width,
	uint32_t base_height)
{
	gs_texrender_reset(texrender);

	if (!gs_texrender_begin(texrender, base_width, base_height))
		return NULL;

	struct vec4 clear_color;
	vec4_zero(&clear_color);
	gs_clear(GS_CLEAR_COLOR, &clear_color, 0.0f, 0);

	gs_set_viewport(0, 0, base_width, base_height);
	gs_ortho(0.0f, (float)base_width, 0.0f, (float)base_height, -100.0f, 100.0f);

	gs_blend_state_push();
	gs_reset_blend_state();
	obs_source_video_render(target_source);
	gs_blend_state_pop();

	gs_texrender_end(texrender);

	return gs_texrender_get_texture(texrender);
}

/* Draw alpha-packed output from a pre-rendered source texture.
 * src_width/src_height pick the packing layout; out_* is the draw size.
 * This is cheap (single effect pass). */
static void draw_alpha_packed(
	gs_texture_t *source_tex,
	gs_effect_t *effect,
	gs_eparam_t *param_image,
	gs_eparam_t *param_multiplier,
	uint32_t src_width,
	uint32_t src_height,
	uint32_t out_width,
	uint32_t out_height)
{
	if (!source_tex)
		return;

	if (param_image)
		gs_effect_set_texture(param_image, source_tex);

	if (param_multiplier)
		gs_effect_set_float(param_multiplier, 1.0f);

	set_packing_layout(effect, src_width, src_height);

	gs_blend_state_push();
	gs_enable_blending(false);

	while (gs_effect_loop(effect, "Draw"))
		gs_draw_sprite(source_tex, 0, out_width, out_height);

	gs_blend_state_pop();
}

/* Ensure target source is rendered to cache. Returns cached texture.
 * Called on the graphics thread by render functions. */
static gs_texture_t *ensure_target_cached(
	struct alpha_packer_source_data *src,
	uint32_t base_width,
	uint32_t base_height)
{
	if (src->cache_valid &&
	    src->cached_width == base_width &&
	    src->cached_height == base_height) {
		return gs_texrender_get_texture(src->cached_render);
	}

	gs_texture_t *tex = render_target_to_texrender(
		src->target_source, src->cached_render,
		base_width, base_height);

	if (tex) {
		src->cache_valid = true;
		src->cached_width = base_width;
		src->cached_height = base_height;
	}

	return tex;
}

/* ============================================================================
 * Proxy Source for obs_view rendering
 * This source renders the alpha-packed content for the view to capture
 * ============================================================================ */

static const char *proxy_source_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return "Alpha Packer Proxy";
}

static void *proxy_source_create(obs_data_t *settings, obs_source_t *context)
{
	UNUSED_PARAMETER(settings);
	UNUSED_PARAMETER(context);
	return bzalloc(1);
}

static void proxy_source_destroy(void *data)
{
	bfree(data);
}

static uint32_t proxy_source_get_width(void *data)
{
	UNUSED_PARAMETER(data);
	if (!recording_mutex_trylock())
		return 0;
	uint32_t w = 0;
	if (g_recording_instance && g_recording_instance->output_width > 0)
		w = g_recording_instance->output_width;
	else if (g_recording_instance && g_recording_instance->target_source) {
		uint32_t h;
		get_packed_size(
			obs_source_get_base_width(g_recording_instance->target_source),
			obs_source_get_base_height(g_recording_instance->target_source),
			&w, &h);
	}
	recording_mutex_unlock();
	return w;
}

static uint32_t proxy_source_get_height(void *data)
{
	UNUSED_PARAMETER(data);
	if (!recording_mutex_trylock())
		return 0;
	uint32_t h = 0;
	if (g_recording_instance && g_recording_instance->output_height > 0)
		h = g_recording_instance->output_height;
	else if (g_recording_instance && g_recording_instance->target_source) {
		uint32_t w;
		get_packed_size(
			obs_source_get_base_width(g_recording_instance->target_source),
			obs_source_get_base_height(g_recording_instance->target_source),
			&w, &h);
	}
	recording_mutex_unlock();
	return h;
}

static void proxy_source_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(data);
	UNUSED_PARAMETER(effect);

	/* Use trylock to avoid deadlock with UI thread.
	 * The UI thread may hold recording_mutex while calling OBS APIs
	 * that internally acquire the graphics context (held by this
	 * render thread). Using trylock means we simply skip rendering
	 * this frame if the mutex is contended — no visual impact since
	 * the recording pipeline is being set up/torn down anyway. */
	if (!recording_mutex_trylock())
		return;

	if (!g_recording_instance || !g_recording_instance->target_source) {
		recording_mutex_unlock();
		return;
	}

	struct alpha_packer_source_data *src = g_recording_instance;

	uint32_t base_width = obs_source_get_base_width(src->target_source);
	uint32_t base_height = obs_source_get_base_height(src->target_source);

	if (base_width == 0 || base_height == 0) {
		recording_mutex_unlock();
		return;
	}

	uint32_t out_width, out_height;
	get_packed_size(base_width, base_height, &out_width, &out_height);
	if (src->output_width > 0)
		out_width = src->output_width;
	if (src->output_height > 0)
		out_height = src->output_height;

	/* (#2) Try to reuse active Source's cached target render to avoid
	 * rendering the same target source twice per frame. */
	gs_texture_t *tex = NULL;
	if (g_active_source &&
	    g_active_source->cache_valid &&
	    g_active_source->target_source == src->target_source &&
	    g_active_source->cached_width == base_width &&
	    g_active_source->cached_height == base_height) {
		tex = gs_texrender_get_texture(g_active_source->cached_render);
	}

	if (!tex) {
		/* No cached texture available, render target ourselves */
		tex = render_target_to_texrender(src->target_source,
			src->texrender, base_width, base_height);
	}

	draw_alpha_packed(tex, src->effect, src->param_image,
		src->param_multiplier, base_width, base_height,
		out_width, out_height);

	recording_mutex_unlock();
}

static struct obs_source_info proxy_source_info = {
	.id = "alpha_packer_proxy",
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_CAP_DISABLED,
	.get_name = proxy_source_get_name,
	.create = proxy_source_create,
	.destroy = proxy_source_destroy,
	.get_width = proxy_source_get_width,
	.get_height = proxy_source_get_height,
	.video_render = proxy_source_render,
};

/* ============================================================================
 * Alpha Packer Source functions
 * ============================================================================ */

static const char *alpha_source_get_name(void *unused)
{
	UNUSED_PARAMETER(unused);
	return obs_module_text("AlphaPacker.Source.Name");
}

static void alpha_source_update(void *data, obs_data_t *settings);

static void *alpha_source_create(obs_data_t *settings, obs_source_t *context)
{
	struct alpha_packer_source_data *src = bzalloc(sizeof(*src));
	char *effect_path = obs_module_file("alpha-packer.effect");

	src->context = context;

	obs_enter_graphics();
	src->effect = gs_effect_create_from_file(effect_path, NULL);
	src->texrender = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
	src->cached_render = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
	obs_leave_graphics();

	bfree(effect_path);

	if (!src->effect) {
		obs_enter_graphics();
		gs_texrender_destroy(src->texrender);
		gs_texrender_destroy(src->cached_render);
		obs_leave_graphics();
		bfree(src);
		return NULL;
	}

	src->param_image = gs_effect_get_param_by_name(src->effect, "image");
	src->param_multiplier = gs_effect_get_param_by_name(src->effect, "multiplier");
	src->owns_effect = true;

	g_active_source = src;

	alpha_source_update(src, settings);
	return src;
}

static void alpha_source_stop_recording(struct alpha_packer_source_data *src);

static void alpha_source_destroy(void *data)
{
	struct alpha_packer_source_data *src = data;

	if (ap_atomic_load_long(&src->recording))
		alpha_source_stop_recording(src);

	/* (#2) If Dock is borrowing our effect, give it its own copy
	 * before we destroy ours. */
	if (g_recording_instance && !g_recording_instance->owns_effect &&
	    g_recording_instance->effect == src->effect) {
		char *epath = obs_module_file("alpha-packer.effect");
		obs_enter_graphics();
		g_recording_instance->effect =
			gs_effect_create_from_file(epath, NULL);
		obs_leave_graphics();
		bfree(epath);
		if (g_recording_instance->effect) {
			g_recording_instance->param_image =
				gs_effect_get_param_by_name(
					g_recording_instance->effect, "image");
			g_recording_instance->param_multiplier =
				gs_effect_get_param_by_name(
					g_recording_instance->effect, "multiplier");
			g_recording_instance->owns_effect = true;
		}
	}

	if (g_active_source == src)
		g_active_source = NULL;

	if (src->target_source)
		obs_source_release(src->target_source);

	obs_enter_graphics();
	gs_effect_destroy(src->effect);
	gs_texrender_destroy(src->texrender);
	gs_texrender_destroy(src->cached_render);
	obs_leave_graphics();

	bfree(src->source_name);
	bfree(src->record_path);
	bfree(src->encoder_id);
	bfree(src);
}

static void alpha_source_update(void *data, obs_data_t *settings)
{
	struct alpha_packer_source_data *src = data;

	const char *source_name = obs_data_get_string(settings, S_SOURCE);

	/* Prevent selecting ourselves as the target source — this would
	 * cause infinite recursive rendering and crash OBS. */
	const char *self_name = obs_source_get_name(src->context);
	if (source_name && *source_name && self_name &&
	    strcmp(source_name, self_name) == 0) {
		blog(LOG_WARNING, "[alpha_packer] Cannot select self as "
		     "target source, ignoring");
		source_name = "";
	}

	if (!src->source_name || strcmp(src->source_name, source_name) != 0) {
		bfree(src->source_name);
		src->source_name = bstrdup(source_name);

		if (src->target_source) {
			obs_source_release(src->target_source);
			src->target_source = NULL;
		}

		if (source_name && *source_name) {
			src->target_source = obs_get_source_by_name(source_name);
		}
	}

	bfree(src->record_path);
	src->record_path = bstrdup(obs_data_get_string(settings, S_RECORD_PATH));

	bfree(src->encoder_id);
	src->encoder_id = bstrdup(obs_data_get_string(settings, S_ENCODER));

	src->bitrate = (int)obs_data_get_int(settings, S_BITRATE);
	src->cqp = (int)obs_data_get_int(settings, S_CQP);
	src->rate_control = (int)obs_data_get_int(settings, S_RATE_CONTROL);
	src->output_scale = (int)obs_data_get_int(settings, S_OUTPUT_SCALE);
	src->fps_mode = (int)obs_data_get_int(settings, S_FPS_MODE);
}

static void alpha_source_tick(void *data, float seconds)
{
	struct alpha_packer_source_data *src = data;

	/* (#2) Invalidate render cache each frame so the next render call
	 * re-captures the target source. proxy_source_render (recording view)
	 * can then reuse this cache instead of rendering the target again. */
	src->cache_valid = false;

	src->width = 0;
	src->height = 0;

	if (src->target_source) {
		src->width = obs_source_get_base_width(src->target_source);
		src->height = obs_source_get_base_height(src->target_source);
	}

	UNUSED_PARAMETER(seconds);
}

static void alpha_source_render(void *data, gs_effect_t *effect)
{
	UNUSED_PARAMETER(effect);

	struct alpha_packer_source_data *src = data;

	if (!src->target_source || src->width == 0 || src->height == 0)
		return;

	/* Guard against recursive rendering: if the target source is (or
	 * contains) a scene that includes this alpha_packer_source, OBS will
	 * call alpha_source_render again while we are already inside
	 * obs_source_video_render(target). Without this guard the infinite
	 * recursion overflows the stack and crashes. */
	if (src->rendering)
		return;

	src->rendering = true;

	/* (#2) Render target to cache (or reuse if already cached this frame).
	 * proxy_source_render can then reuse this cached texture. */
	gs_texture_t *tex = ensure_target_cached(src, src->width, src->height);

	uint32_t out_width, out_height;
	get_packed_size(src->width, src->height, &out_width, &out_height);
	draw_alpha_packed(tex, src->effect, src->param_image,
		src->param_multiplier, src->width, src->height,
		out_width, out_height);

	src->rendering = false;
}

static uint32_t alpha_source_width(void *data)
{
	struct alpha_packer_source_data *src = data;
	uint32_t w, h;
	get_packed_size(src->width, src->height, &w, &h);
	return w;
}

static uint32_t alpha_source_height(void *data)
{
	struct alpha_packer_source_data *src = data;
	uint32_t w, h;
	get_packed_size(src->width, src->height, &w, &h);
	return h;
}

/* Source enumeration for property list */
struct source_enum_info {
	obs_property_t *list;
	obs_source_t *self;
};

static bool enum_video_sources(void *data, obs_source_t *source)
{
	struct source_enum_info *info = data;
	uint32_t flags = obs_source_get_output_flags(source);

	if (source == info->self)
		return true;
	if ((flags & OBS_SOURCE_VIDEO) == 0)
		return true;

	const char *name = obs_source_get_name(source);
	if (name && *name)
		obs_property_list_add_string(info->list, name, name);

	return true;
}

/* Helper: Check if encoder is ProRes type */
static bool is_prores_encoder(const char *encoder_id)
{
	if (!encoder_id)
		return false;
	return strstr(encoder_id, "prores") != NULL ||
	       strstr(encoder_id, "apcn") != NULL ||
	       strstr(encoder_id, "apch") != NULL ||
	       strstr(encoder_id, "apcs") != NULL ||
	       strstr(encoder_id, "apco") != NULL ||
	       strstr(encoder_id, "ap4h") != NULL;
}

/* Helper: Align value to multiple of 16 (for hardware encoder compatibility) */
static uint32_t align_to_16(uint32_t value)
{
	return (value + 15) & ~15;
}

/* Helper: Check if encoder is H264 hardware encoder */
static bool is_h264_hw_encoder(const char *encoder_id)
{
	if (!encoder_id)
		return false;
	return strstr(encoder_id, "ave.avc") != NULL ||
	       (strstr(encoder_id, "h264") != NULL &&
	        strstr(encoder_id, "videotoolbox") != NULL &&
	        strstr(encoder_id, "vcp") == NULL);
}

/* Helper: Check if encoder is H.264 encoder (software or hardware) */
static bool is_h264_encoder(const char *encoder_id)
{
	if (!encoder_id)
		return false;
	return strstr(encoder_id, "x264") != NULL ||
	       strstr(encoder_id, "h264") != NULL ||
	       strstr(encoder_id, "avc") != NULL ||
	       (strstr(encoder_id, "nvenc") != NULL &&
	        strstr(encoder_id, "hevc") == NULL &&
	        strstr(encoder_id, "av1") == NULL);
}

/* Helper: Calculate H.264 macroblocks for given resolution */
static uint32_t calculate_h264_macroblocks(uint32_t width, uint32_t height)
{
	uint32_t mb_width = (width + 15) / 16;
	uint32_t mb_height = (height + 15) / 16;
	return mb_width * mb_height;
}

/* H.264 Level 6.2 maximum macroblocks per frame */
#define H264_LEVEL_62_MAX_MACROBLOCKS 139264

/* Helper: Check if resolution exceeds H.264 limits */
static bool exceeds_h264_limits(uint32_t width, uint32_t height)
{
	return calculate_h264_macroblocks(width, height) > H264_LEVEL_62_MAX_MACROBLOCKS;
}

/* Helper: Get best available HEVC/AV1 encoder for fallback on Windows */
static const char *get_windows_hevc_fallback_encoder(void)
{
	if (obs_get_encoder_caps("obs_nvenc_hevc_tex"))
		return "obs_nvenc_hevc_tex";
	if (obs_get_encoder_caps("obs_nvenc_av1_tex"))
		return "obs_nvenc_av1_tex";
	if (obs_get_encoder_caps("obs_qsv11_hevc"))
		return "obs_qsv11_hevc";
	if (obs_get_encoder_caps("obs_qsv11_av1"))
		return "obs_qsv11_av1";
	if (obs_get_encoder_caps("h265_texture_amf"))
		return "h265_texture_amf";
	if (obs_get_encoder_caps("av1_texture_amf"))
		return "av1_texture_amf";
	return NULL;
}

/* NVENC H.264 maximum dimension */
#define NVENC_H264_MAX_DIMENSION 4096
/* NVENC HEVC/AV1 maximum dimension */
#define NVENC_MAX_DIMENSION 8192

/* VideoToolbox H.264 硬编上限，按 4096x2304 处理；
 * 原代码只查高度 2304，左右并布局下宽度也可能超限，故补宽度。 */
#define VT_H264_MAX_WIDTH  4096
#define VT_H264_MAX_HEIGHT 2304

/* ============================================================================
 * Encoder Configuration Profiles (table-driven) (#3)
 * Replaces the if-else chain with a registration table.
 * To add a new encoder, add an entry to encoder_profiles[].
 * ============================================================================ */

typedef void (*encoder_configure_fn)(obs_data_t *settings, int rate_control,
                                      int bitrate, int cqp,
                                      uint32_t out_width, uint32_t out_height);

typedef struct encoder_profile {
	const char *id_pattern;         /* substring match, NULL = default fallback */
	bool is_hardware;
	encoder_configure_fn configure; /* NULL = no config needed (e.g. ProRes) */
} encoder_profile_t;

/* Forward declaration for profile lookup */
static const encoder_profile_t *find_encoder_profile(const char *encoder_id);

/* Shared: set common hardware encoder properties */
static void set_hw_encoder_common(obs_data_t *s, const char *bf_key)
{
	obs_data_set_string(s, "profile", "main");
	obs_data_set_int(s, bf_key, 0);
	obs_data_set_int(s, "keyint_sec", 2);
}

/* Shared: set max_bitrate for high-resolution encoding */
static void set_high_res_max_bitrate(obs_data_t *s, int bitrate,
                                      uint32_t w, uint32_t h)
{
	uint64_t pixels = (uint64_t)w * h;
	if (pixels > (uint64_t)1920 * 1080 * 2) {
		int max_br = bitrate > 0 ? bitrate * 2 : 50000;
		obs_data_set_int(s, "max_bitrate", max_br);
	}
}

static void configure_videotoolbox(obs_data_t *s, int rate_control,
                                    int bitrate, int cqp,
                                    uint32_t out_width, uint32_t out_height)
{
	if (rate_control == 2) {
		double quality = 1.0 - (cqp / 51.0);
		obs_data_set_double(s, "quality", quality);
		obs_data_set_string(s, "rate_control", "CRF");
	} else if (rate_control == 1) {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "VBR");
	} else {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "CBR");
	}
	set_hw_encoder_common(s, "bframes");
	set_high_res_max_bitrate(s, bitrate, out_width, out_height);
}

static void configure_amf(obs_data_t *s, int rate_control,
                           int bitrate, int cqp,
                           uint32_t out_width, uint32_t out_height)
{
	uint64_t total_pixels = (uint64_t)out_width * out_height;

	if (rate_control == 2) {
		obs_data_set_int(s, "cqp", cqp);
		obs_data_set_string(s, "rate_control", "CQP");
	} else if (rate_control == 1) {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "VBR_LAT");
	} else {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "CBR");
	}

	set_hw_encoder_common(s, "bf");

	if (total_pixels > 8000000) {
		obs_data_set_string(s, "preset", "speed");
		obs_data_set_string(s, "usage", "ultralowlatency");
		obs_data_set_bool(s, "vbaq", false);
		obs_data_set_bool(s, "enforce_hrd", false);
		blog(LOG_INFO, "[alpha_packer] High resolution %ux%u: "
		     "using AMF speed/ULL preset", out_width, out_height);
	} else {
		obs_data_set_string(s, "preset", "balanced");
		obs_data_set_string(s, "usage", "lowlatency");
	}
	set_high_res_max_bitrate(s, bitrate, out_width, out_height);
}

static void configure_qsv(obs_data_t *s, int rate_control,
                           int bitrate, int cqp,
                           uint32_t out_width, uint32_t out_height)
{
	uint64_t total_pixels = (uint64_t)out_width * out_height;

	if (rate_control == 2) {
		obs_data_set_int(s, "cqp", cqp);
		obs_data_set_string(s, "rate_control", "CQP");
	} else if (rate_control == 1) {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "VBR");
	} else {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "CBR");
	}

	set_hw_encoder_common(s, "bf");

	if (total_pixels > 8000000) {
		obs_data_set_int(s, "target_usage", 7);
		obs_data_set_bool(s, "lookahead", false);
		blog(LOG_INFO, "[alpha_packer] High resolution %ux%u: "
		     "using QSV speed preset (TU7)", out_width, out_height);
	} else {
		obs_data_set_int(s, "target_usage", 4);
	}
	set_high_res_max_bitrate(s, bitrate, out_width, out_height);
}

static void configure_nvenc(obs_data_t *s, int rate_control,
                            int bitrate, int cqp,
                            uint32_t out_width, uint32_t out_height)
{
	uint64_t total_pixels = (uint64_t)out_width * out_height;

	if (rate_control == 2) {
		obs_data_set_int(s, "cqp", cqp);
		obs_data_set_string(s, "rate_control", "CQP");
	} else if (rate_control == 1) {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "VBR");
	} else {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "CBR");
	}

	set_hw_encoder_common(s, "bf");

	if (total_pixels > 8000000) {
		obs_data_set_string(s, "preset", "p1");
		obs_data_set_string(s, "tune", "ull");
		obs_data_set_string(s, "multipass", "disabled");
		obs_data_set_bool(s, "lookahead", false);
		obs_data_set_bool(s, "psycho_aq", false);
		obs_data_set_bool(s, "adaptive_quantization", false);
		blog(LOG_INFO, "[alpha_packer] High resolution %ux%u: "
		     "using NVENC P1/ULL preset", out_width, out_height);
	} else {
		obs_data_set_string(s, "preset", "p4");
		obs_data_set_string(s, "tune", "ll");
	}
	set_high_res_max_bitrate(s, bitrate, out_width, out_height);
}

static void configure_x264(obs_data_t *s, int rate_control,
                            int bitrate, int cqp,
                            uint32_t out_width, uint32_t out_height)
{
	if (rate_control == 2) {
		obs_data_set_int(s, "crf", cqp);
		obs_data_set_string(s, "rate_control", "CRF");
	} else if (rate_control == 1) {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "VBR");
	} else {
		obs_data_set_int(s, "bitrate", bitrate);
		obs_data_set_string(s, "rate_control", "CBR");
	}

	uint64_t total_pixels = (uint64_t)out_width * out_height;

	if (total_pixels > 8000000) {
		obs_data_set_string(s, "preset", "ultrafast");
		obs_data_set_string(s, "tune", "zerolatency");
		obs_data_set_string(s, "x264opts",
			"bframes=0:ref=1:rc-lookahead=0:sync-lookahead=0:"
			"me=dia:subme=0:trellis=0");
		blog(LOG_WARNING, "[alpha_packer] High resolution %ux%u with x264: "
		     "using ultrafast preset. Consider using NVENC/HEVC "
		     "for better performance.", out_width, out_height);
	} else if (total_pixels > 4000000) {
		obs_data_set_string(s, "preset", "superfast");
		obs_data_set_string(s, "tune", "zerolatency");
	} else {
		obs_data_set_string(s, "preset", "veryfast");
	}
}

static const encoder_profile_t encoder_profiles[] = {
	{"videotoolbox", true,  configure_videotoolbox},
	{"com.apple",    true,  configure_videotoolbox},
	{"amf",          true,  configure_amf},
	{"qsv",          true,  configure_qsv},
	{"nvenc",        true,  configure_nvenc},
	{"prores",       true,  NULL},
	{"apcn",         true,  NULL},
	{"apch",         true,  NULL},
	{"apcs",         true,  NULL},
	{"apco",         true,  NULL},
	{"ap4h",         true,  NULL},
	{NULL,           false, configure_x264},  /* default: software */
};

#define NUM_ENCODER_PROFILES \
	(sizeof(encoder_profiles) / sizeof(encoder_profiles[0]))

static const encoder_profile_t *find_encoder_profile(const char *encoder_id)
{
	if (encoder_id) {
		for (size_t i = 0; i < NUM_ENCODER_PROFILES; i++) {
			if (encoder_profiles[i].id_pattern &&
			    strstr(encoder_id, encoder_profiles[i].id_pattern))
				return &encoder_profiles[i];
		}
	}
	return &encoder_profiles[NUM_ENCODER_PROFILES - 1];
}

/* Create fully-configured encoder settings via profile table dispatch */
static obs_data_t *configure_encoder_settings(
	const char *encoder_id, int rate_control, int bitrate, int cqp,
	uint32_t out_width, uint32_t out_height)
{
	obs_data_t *settings = obs_data_create();
	const encoder_profile_t *profile = find_encoder_profile(encoder_id);
	if (profile->configure)
		profile->configure(settings, rate_control, bitrate, cqp,
		                   out_width, out_height);
	return settings;
}

/* ============================================================================
 * Recording Sub-functions (#3: extracted from alpha_source_start_recording)
 * ============================================================================ */

/* Calculate output dimensions after applying scale mode.
 * packed_width/packed_height are already packed (see get_packed_size). */
static void calculate_scaled_dimensions(
	uint32_t packed_width, uint32_t packed_height, int scale_mode,
	uint32_t *out_width, uint32_t *out_height)
{
	*out_width = packed_width;
	*out_height = packed_height;

	if (scale_mode == 3) {
		uint64_t pixels = (uint64_t)(*out_width) * (*out_height);
		if (pixels > 8000000)
			scale_mode = 2;
		else if (pixels > 4000000)
			scale_mode = 1;
		else
			scale_mode = 0;
	}

	if (scale_mode == 1) {
		*out_width = (*out_width * 3) / 4;
		*out_height = (*out_height * 3) / 4;
		blog(LOG_INFO, "[alpha_packer] Output scaled to 75%%: %ux%u",
		     *out_width, *out_height);
	} else if (scale_mode == 2) {
		*out_width = *out_width / 2;
		*out_height = *out_height / 2;
		blog(LOG_INFO, "[alpha_packer] Output scaled to 50%%: %ux%u",
		     *out_width, *out_height);
	}
}

/* Resolve encoder ID: apply platform-specific fallback rules.
 * May modify out_width/out_height for NVENC dimension limits.
 * Returns resolved encoder_id, or NULL if no suitable encoder. */
static const char *resolve_encoder_id(
	const char *encoder_id,
	uint32_t *out_width, uint32_t *out_height)
{
#ifdef __APPLE__
	if (is_h264_hw_encoder(encoder_id) &&
	    (*out_height > VT_H264_MAX_HEIGHT || *out_width > VT_H264_MAX_WIDTH)) {
		blog(LOG_WARNING, "[alpha_packer] H264 hardware encoder does not "
		     "support %ux%u, falling back to HEVC hardware encoder",
		     *out_width, *out_height);
		encoder_id = "com.apple.videotoolbox.videoencoder.ave.hevc";
	}
#elif defined(_WIN32)
	if (is_h264_encoder(encoder_id) &&
	    exceeds_h264_limits(*out_width, *out_height)) {
		uint32_t macroblocks =
			calculate_h264_macroblocks(*out_width, *out_height);
		blog(LOG_WARNING, "[alpha_packer] Resolution %ux%u (%u macroblocks)"
		     " exceeds H.264 Level 6.2 limit (%u macroblocks)",
		     *out_width, *out_height, macroblocks,
		     H264_LEVEL_62_MAX_MACROBLOCKS);

		const char *fallback = get_windows_hevc_fallback_encoder();
		if (fallback) {
			blog(LOG_INFO, "[alpha_packer] Falling back to "
			     "encoder: %s", fallback);
			encoder_id = fallback;
		} else {
			blog(LOG_ERROR, "[alpha_packer] No suitable encoder "
			     "for resolution %ux%u. Please reduce source "
			     "resolution or use HEVC/AV1 encoder.",
			     *out_width, *out_height);
			return NULL;
		}
	}

	if (is_h264_encoder(encoder_id) &&
	    strstr(encoder_id, "nvenc") != NULL) {
		if (*out_width > NVENC_H264_MAX_DIMENSION ||
		    *out_height > NVENC_H264_MAX_DIMENSION) {
			blog(LOG_WARNING, "[alpha_packer] Resolution %ux%u "
			     "exceeds NVENC H.264 max dimension (%u), "
			     "falling back to HEVC",
			     *out_width, *out_height,
			     NVENC_H264_MAX_DIMENSION);
			const char *fallback =
				get_windows_hevc_fallback_encoder();
			if (fallback) {
				blog(LOG_INFO, "[alpha_packer] Falling back "
				     "to encoder: %s", fallback);
				encoder_id = fallback;
			} else {
				blog(LOG_ERROR, "[alpha_packer] No HEVC/AV1 "
				     "encoder available for fallback");
				return NULL;
			}
		}
	}

	if (strstr(encoder_id, "nvenc") != NULL) {
		if (*out_height > NVENC_MAX_DIMENSION ||
		    *out_width > NVENC_MAX_DIMENSION) {
			blog(LOG_WARNING, "[alpha_packer] Resolution %ux%u "
			     "exceeds NVENC max dimension (%u)",
			     *out_width, *out_height, NVENC_MAX_DIMENSION);

			float scale = 1.0f;
			if (*out_height > NVENC_MAX_DIMENSION)
				scale = (float)NVENC_MAX_DIMENSION /
				        (float)*out_height;
			if (*out_width > NVENC_MAX_DIMENSION) {
				float ws = (float)NVENC_MAX_DIMENSION /
				           (float)*out_width;
				if (ws < scale)
					scale = ws;
			}

			*out_width = ((uint32_t)(*out_width * scale)) & ~15;
			*out_height = ((uint32_t)(*out_height * scale)) & ~15;
			if (*out_width < 256) *out_width = 256;
			if (*out_height < 256) *out_height = 256;

			blog(LOG_INFO, "[alpha_packer] Auto-scaled to %ux%u "
			     "to fit NVENC limits", *out_width, *out_height);
		}
	}
#endif
	return encoder_id;
}

/* Set up recording pipeline: view, proxy, output, encoders.
 * Returns true on success. Caller must cleanup on failure. */
static bool setup_recording_pipeline(
	struct alpha_packer_source_data *src,
	const char *encoder_id,
	const struct obs_video_info *ovi,
	uint32_t out_width, uint32_t out_height)
{
	src->record_view = obs_view_create();
	if (!src->record_view)
		return false;

	src->proxy_source = obs_source_create_private("alpha_packer_proxy",
		"alpha_packer_proxy_instance", NULL);
	if (!src->proxy_source)
		return false;

	obs_view_set_source(src->record_view, 0, src->proxy_source);
	obs_source_inc_active(src->proxy_source);
	obs_source_inc_showing(src->proxy_source);

	struct obs_video_info view_ovi = *ovi;
	view_ovi.base_width = out_width;
	view_ovi.base_height = out_height;
	view_ovi.output_width = out_width;
	view_ovi.output_height = out_height;
	view_ovi.gpu_conversion = true;

	/* Determine frame rate divisor */
	const encoder_profile_t *profile = find_encoder_profile(encoder_id);
	uint32_t frame_rate_divisor = 1;

	if (src->fps_mode == 0) {
		uint64_t total_pixels = (uint64_t)out_width * out_height;
		if (!profile->is_hardware && total_pixels > 8000000 &&
		    ovi->fps_num > 30) {
			frame_rate_divisor = 2;
			blog(LOG_INFO, "[alpha_packer] High resolution %ux%u "
			     "with software encoder, frame_rate_divisor=%u "
			     "for ~%ufps", out_width, out_height,
			     frame_rate_divisor,
			     ovi->fps_num / frame_rate_divisor);
		}
	} else if (src->fps_mode == 1) {
		if (ovi->fps_num >= 48)
			frame_rate_divisor = 2;
		blog(LOG_INFO, "[alpha_packer] FPS mode set to 30fps, "
		     "frame_rate_divisor=%u", frame_rate_divisor);
	}

	src->view_video = obs_view_add2(src->record_view, &view_ovi);
	if (!src->view_video)
		return false;

	/* Build output path */
	const char *extension = is_prores_encoder(encoder_id) ? "mov" : "mp4";
	time_t now = time(NULL);
	struct tm tm_buf;
#ifdef _WIN32
	localtime_s(&tm_buf, &now);
#else
	localtime_r(&now, &tm_buf);
#endif
	struct tm *t = &tm_buf;

	struct dstr output_path;
	dstr_init(&output_path);
	dstr_printf(&output_path,
		"%s/alpha_pack_%04d%02d%02d_%02d%02d%02d.%s",
		src->record_path,
		t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
		t->tm_hour, t->tm_min, t->tm_sec, extension);

	obs_data_t *output_settings = obs_data_create();
	obs_data_set_string(output_settings, "path", output_path.array);
	dstr_free(&output_path);

	src->output = obs_output_create("ffmpeg_muxer",
		"alpha_packer_output", output_settings, NULL);
	obs_data_release(output_settings);

	if (!src->output)
		return false;

	/* Create and configure video encoder */
	obs_data_t *enc_settings = configure_encoder_settings(
		encoder_id, src->rate_control, src->bitrate, src->cqp,
		out_width, out_height);

	src->video_encoder = obs_video_encoder_create(encoder_id,
		"alpha_packer_video_encoder", enc_settings, NULL);
	obs_data_release(enc_settings);

	if (!src->video_encoder)
		return false;

	if (frame_rate_divisor > 1) {
		obs_encoder_set_frame_rate_divisor(src->video_encoder,
			frame_rate_divisor);
		blog(LOG_INFO, "[alpha_packer] Applied frame_rate_divisor=%u "
		     "to encoder", frame_rate_divisor);
	}

	obs_encoder_set_video(src->video_encoder, src->view_video);

	/* Create audio encoder */
	obs_data_t *audio_settings = obs_data_create();
	obs_data_set_int(audio_settings, "bitrate", 128);

	src->audio_encoder = obs_audio_encoder_create("ffmpeg_aac",
		"alpha_packer_audio_encoder", audio_settings, 0, NULL);
	obs_data_release(audio_settings);

	if (src->audio_encoder) {
		obs_encoder_set_audio(src->audio_encoder, obs_get_audio());
	} else {
		blog(LOG_WARNING, "[alpha_packer] Failed to create audio encoder, recording will have no audio");
	}

	obs_output_set_video_encoder(src->output, src->video_encoder);
	if (src->audio_encoder)
		obs_output_set_audio_encoder(src->output,
			src->audio_encoder, 0);

	return true;
}

/* ============================================================================
 * Recording cleanup helper (#2: eliminates repeated cleanup code)
 * ============================================================================ */

static void cleanup_recording_resources(struct alpha_packer_source_data *src)
{
	if (src->video_encoder) {
		obs_encoder_release(src->video_encoder);
		src->video_encoder = NULL;
	}
	if (src->audio_encoder) {
		obs_encoder_release(src->audio_encoder);
		src->audio_encoder = NULL;
	}
	if (src->output) {
		obs_output_release(src->output);
		src->output = NULL;
	}
	if (src->record_view && src->view_video) {
		obs_view_remove(src->record_view);
		src->view_video = NULL;
	}
	if (src->record_view) {
		obs_view_set_source(src->record_view, 0, NULL);
	}
	if (src->proxy_source) {
		obs_source_dec_showing(src->proxy_source);
		obs_source_dec_active(src->proxy_source);
		obs_source_release(src->proxy_source);
		src->proxy_source = NULL;
	}
	if (src->record_view) {
		obs_view_destroy(src->record_view);
		src->record_view = NULL;
	}
}

/* ============================================================================
 * Recording start/stop
 * ============================================================================ */

static void alpha_source_start_recording(struct alpha_packer_source_data *src)
{
	if (ap_atomic_load_long(&src->recording) ||
	    !src->record_path || !*src->record_path)
		return;

	if (!src->target_source || src->width == 0 || src->height == 0)
		return;

	struct obs_video_info ovi;
	if (!obs_get_video_info(&ovi))
		return;

	/* Step 1: Calculate scaled output dimensions (#3) */
	uint32_t packed_width, packed_height;
	get_packed_size(src->width, src->height, &packed_width, &packed_height);

	uint32_t out_width, out_height;
	calculate_scaled_dimensions(packed_width, packed_height,
	                            src->output_scale, &out_width, &out_height);

	/* Step 2: Resolve encoder with platform-specific fallback (#3) */
	const char *encoder_id = src->encoder_id;
	if (!encoder_id || !*encoder_id)
		encoder_id = "obs_x264";

	encoder_id = resolve_encoder_id(encoder_id, &out_width, &out_height);
	if (!encoder_id)
		return;

	/* Step 3: Align for hardware encoders (#3: via profile table) */
	const encoder_profile_t *profile = find_encoder_profile(encoder_id);
	if (profile->is_hardware) {
		out_width = align_to_16(out_width);
		out_height = align_to_16(out_height);
	}

	src->output_width = out_width;
	src->output_height = out_height;

	/* Step 4: Set up pipeline (view, proxy, output, encoders) (#3) */
	if (!setup_recording_pipeline(src, encoder_id, &ovi,
	                              out_width, out_height))
		goto fail;

	/* Step 5: Connect stop signal and start recording */
	ap_atomic_set_long(&g_output_stopped, false);
	{
		signal_handler_t *handler =
			obs_output_get_signal_handler(src->output);
		if (handler)
			signal_handler_connect(handler, "stop",
			                       on_output_stop, NULL);
	}

	if (obs_output_start(src->output)) {
		ap_atomic_set_long(&src->recording, true);
		src->record_start_time = os_gettime_ns();
		blog(LOG_INFO, "[alpha_packer] Recording started: %ux%u, "
		     "encoder=%s", src->output_width, src->output_height,
		     encoder_id);
		return;
	}

	blog(LOG_ERROR, "[alpha_packer] Failed to start output");

fail:
	cleanup_recording_resources(src);
	src->output_width = 0;
	src->output_height = 0;
}

static void alpha_source_stop_recording(struct alpha_packer_source_data *src)
{
	if (!ap_atomic_load_long(&src->recording))
		return;

	ap_atomic_set_long(&g_stopping, true);
	ap_atomic_set_long(&src->recording, false);

	if (src->output) {
		obs_output_signal_stop(src->output, 0); /* OBS_OUTPUT_SUCCESS = 0 */
	}
}

/* Finish cleanup after output has stopped */
static void alpha_source_finish_stop(struct alpha_packer_source_data *src)
{
	/* Disconnect signal handler */
	if (src->output) {
		signal_handler_t *handler = obs_output_get_signal_handler(src->output);
		if (handler) {
			signal_handler_disconnect(handler, "stop", on_output_stop, NULL);
		}
	}

	cleanup_recording_resources(src);

	src->record_start_time = 0;
	src->output_width = 0;
	src->output_height = 0;
	ap_atomic_set_long(&g_stopping, false);
	ap_atomic_set_long(&g_output_stopped, false);
}

static obs_properties_t *alpha_source_properties(void *data)
{
	struct alpha_packer_source_data *src = data;
	obs_properties_t *props = obs_properties_create();

	/* Source selection - enumerate both sources and scenes (#12) */
	obs_property_t *source_list = obs_properties_add_list(props, S_SOURCE,
		obs_module_text("AlphaPacker.Source.Target"),
		OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);

	obs_property_list_add_string(source_list,
		obs_module_text("AlphaPacker.Source.None"), "");

	struct source_enum_info info = {source_list, src ? src->context : NULL};
	obs_enum_sources(enum_video_sources, &info);
	obs_enum_scenes(enum_video_sources, &info);

	return props;
}

static void alpha_source_defaults(obs_data_t *settings)
{
	obs_data_set_default_string(settings, S_SOURCE, "");
	obs_data_set_default_string(settings, S_ENCODER, "obs_x264");
	obs_data_set_default_int(settings, S_BITRATE, 20000);
	obs_data_set_default_int(settings, S_CQP, 18);
	obs_data_set_default_int(settings, S_RATE_CONTROL, 2);
}

static struct obs_source_info alpha_packer_source = {
	.id = SOURCE_ID,
	.type = OBS_SOURCE_TYPE_INPUT,
	.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB,
	.get_name = alpha_source_get_name,
	.create = alpha_source_create,
	.destroy = alpha_source_destroy,
	.update = alpha_source_update,
	.get_properties = alpha_source_properties,
	.get_defaults = alpha_source_defaults,
	.video_tick = alpha_source_tick,
	.video_render = alpha_source_render,
	.get_width = alpha_source_width,
	.get_height = alpha_source_height,
};

/* ============================================================================
 * Exported Functions for Dock Control
 * ============================================================================ */

EXPORT void alpha_packer_start_recording(const char *source_name,
                                          const char *output_path,
                                          const char *encoder_id,
                                          int rate_control,
                                          int bitrate,
                                          int cqp,
                                          int output_scale,
                                          int fps_mode)
{
	/* Phase 1: Stop any existing recording (under lock) */
	recording_mutex_lock();
	if (g_recording_instance && ap_atomic_load_long(&g_recording_instance->recording)) {
		alpha_source_stop_recording(g_recording_instance);
		if (g_recording_instance->output)
			obs_output_force_stop(g_recording_instance->output);
		alpha_source_finish_stop(g_recording_instance);
	}
	bool need_new_instance = (g_recording_instance == NULL);
	bool can_reuse_effect = (!need_new_instance ||
	                         (g_active_source && g_active_source->effect));
	recording_mutex_unlock();

	/* Phase 2: Create GPU resources OUTSIDE the mutex to avoid deadlock
	 * with proxy_source_render which holds graphics context and waits
	 * for recording_mutex. */
	gs_effect_t *new_effect = NULL;
	gs_eparam_t *new_param_image = NULL;
	gs_eparam_t *new_param_multiplier = NULL;
	gs_texrender_t *new_texrender = NULL;
	bool new_owns_effect = false;

	if (need_new_instance && !can_reuse_effect) {
		char *effect_path = obs_module_file("alpha-packer.effect");
		obs_enter_graphics();
		new_effect = gs_effect_create_from_file(effect_path, NULL);
		obs_leave_graphics();
		bfree(effect_path);

		if (!new_effect)
			return;

		new_param_image = gs_effect_get_param_by_name(new_effect, "image");
		new_param_multiplier = gs_effect_get_param_by_name(new_effect, "multiplier");
		new_owns_effect = true;
	}

	if (need_new_instance) {
		obs_enter_graphics();
		new_texrender = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
		obs_leave_graphics();
	}

	/* Phase 3: Re-acquire lock and set up recording instance */
	recording_mutex_lock();

	if (!g_recording_instance) {
		g_recording_instance = bzalloc(sizeof(*g_recording_instance));
		if (!g_recording_instance) {
			recording_mutex_unlock();
			/* Cleanup pre-created GPU resources */
			if (new_effect) {
				obs_enter_graphics();
				gs_effect_destroy(new_effect);
				if (new_texrender)
					gs_texrender_destroy(new_texrender);
				obs_leave_graphics();
			} else if (new_texrender) {
				obs_enter_graphics();
				gs_texrender_destroy(new_texrender);
				obs_leave_graphics();
			}
			return;
		}

		/* Assign GPU resources */
		if (g_active_source && g_active_source->effect) {
			g_recording_instance->effect = g_active_source->effect;
			g_recording_instance->param_image = g_active_source->param_image;
			g_recording_instance->param_multiplier = g_active_source->param_multiplier;
			g_recording_instance->owns_effect = false;
			/* Discard pre-created effect if we ended up reusing */
			if (new_effect) {
				obs_enter_graphics();
				gs_effect_destroy(new_effect);
				obs_leave_graphics();
				new_effect = NULL;
			}
		} else if (new_effect) {
			g_recording_instance->effect = new_effect;
			g_recording_instance->param_image = new_param_image;
			g_recording_instance->param_multiplier = new_param_multiplier;
			g_recording_instance->owns_effect = new_owns_effect;
			new_effect = NULL; /* ownership transferred */
		} else {
			/* No effect available - shouldn't happen but handle gracefully */
			bfree(g_recording_instance);
			g_recording_instance = NULL;
			recording_mutex_unlock();
			if (new_texrender) {
				obs_enter_graphics();
				gs_texrender_destroy(new_texrender);
				obs_leave_graphics();
			}
			return;
		}

		g_recording_instance->texrender = new_texrender;
		new_texrender = NULL; /* ownership transferred */
	}

	/* Set up source */
	bfree(g_recording_instance->source_name);
	g_recording_instance->source_name = bstrdup(source_name);

	if (g_recording_instance->target_source) {
		obs_source_release(g_recording_instance->target_source);
		g_recording_instance->target_source = NULL;
	}

	if (source_name && *source_name) {
		g_recording_instance->target_source = obs_get_source_by_name(source_name);
	}

	if (!g_recording_instance->target_source) {
		goto unlock;
	}

	g_recording_instance->width = obs_source_get_base_width(g_recording_instance->target_source);
	g_recording_instance->height = obs_source_get_base_height(g_recording_instance->target_source);

	if (g_recording_instance->width == 0 || g_recording_instance->height == 0) {
		goto unlock;
	}

	/* Set recording parameters */
	bfree(g_recording_instance->record_path);
	g_recording_instance->record_path = bstrdup(output_path);

	bfree(g_recording_instance->encoder_id);
	g_recording_instance->encoder_id = bstrdup(encoder_id);

	g_recording_instance->rate_control = rate_control;
	g_recording_instance->bitrate = bitrate;
	g_recording_instance->cqp = cqp;
	g_recording_instance->output_scale = output_scale;
	g_recording_instance->fps_mode = fps_mode;

	/* IMPORTANT: Release the mutex BEFORE calling alpha_source_start_recording().
	 * That function calls setup_recording_pipeline() -> obs_view_add2(),
	 * obs_source_create_private(), etc., which internally acquire the OBS
	 * graphics context. If we hold recording_mutex here, we deadlock with
	 * proxy_source_render() which holds graphics context and waits for
	 * recording_mutex (AB-BA deadlock).
	 *
	 * proxy_source_render() uses trylock, so it safely skips frames while
	 * we are setting up the pipeline. The g_recording_instance pointer
	 * itself is stable here (only modified on this UI thread). */
	recording_mutex_unlock();
	alpha_source_start_recording(g_recording_instance);
	return;

unlock:
	recording_mutex_unlock();
}

EXPORT void alpha_packer_stop_recording(void)
{
	recording_mutex_lock();
	if (g_recording_instance && ap_atomic_load_long(&g_recording_instance->recording)) {
		alpha_source_stop_recording(g_recording_instance);
	}
	recording_mutex_unlock();
}

EXPORT bool alpha_packer_is_output_active(void)
{
	if (ap_atomic_load_long(&g_output_stopped))
		return false;

	recording_mutex_lock();
	if (!g_recording_instance || !g_recording_instance->output) {
		recording_mutex_unlock();
		return false;
	}
	obs_output_t *output = g_recording_instance->output;
	recording_mutex_unlock();

	return obs_output_active(output);
}

EXPORT void alpha_packer_force_stop_output(void)
{
	recording_mutex_lock();
	obs_output_t *output = NULL;
	if (g_recording_instance && g_recording_instance->output)
		output = g_recording_instance->output;
	recording_mutex_unlock();

	if (output)
		obs_output_force_stop(output);
}

EXPORT void alpha_packer_finish_stop_recording(void)
{
	recording_mutex_lock();
	if (g_recording_instance) {
		alpha_source_finish_stop(g_recording_instance);
	}
	recording_mutex_unlock();
}

EXPORT bool alpha_packer_is_recording(void)
{
	recording_mutex_lock();
	bool result = g_recording_instance &&
		ap_atomic_load_long(&g_recording_instance->recording);
	recording_mutex_unlock();
	return result;
}

/* (#4) Unified stats API - single call replaces 6 individual getters,
 * reducing cross-module call overhead during the 100ms update timer. */
EXPORT void alpha_packer_get_recording_stats(
	struct alpha_packer_recording_stats *stats)
{
	if (!stats)
		return;

	memset(stats, 0, sizeof(*stats));

	recording_mutex_lock();

	if (!g_recording_instance) {
		recording_mutex_unlock();
		return;
	}

	if (ap_atomic_load_long(&g_recording_instance->recording))
		stats->record_time_ns = os_gettime_ns() -
			g_recording_instance->record_start_time;

	if (g_recording_instance->output) {
		stats->frames_dropped = obs_output_get_frames_dropped(
			g_recording_instance->output);
		stats->output_total_frames = obs_output_get_total_frames(
			g_recording_instance->output);
		stats->total_bytes = obs_output_get_total_bytes(
			g_recording_instance->output);
	}

	if (g_recording_instance->view_video) {
		stats->skipped_frames = video_output_get_skipped_frames(
			g_recording_instance->view_video);
		stats->video_total_frames = video_output_get_total_frames(
			g_recording_instance->view_video);
	}

	recording_mutex_unlock();
}

EXPORT const char *alpha_packer_get_fallback_encoder(const char *encoder_id,
                                                      uint32_t packed_width,
                                                      uint32_t packed_height)
{
#ifdef _WIN32
	if (encoder_id && strstr(encoder_id, "nvenc") != NULL &&
	    is_h264_encoder(encoder_id)) {
		if (packed_width > NVENC_H264_MAX_DIMENSION ||
		    packed_height > NVENC_H264_MAX_DIMENSION) {
			return get_windows_hevc_fallback_encoder();
		}
	}
	if (encoder_id && is_h264_encoder(encoder_id) &&
	    exceeds_h264_limits(packed_width, packed_height)) {
		return get_windows_hevc_fallback_encoder();
	}
#endif
#ifdef __APPLE__
	if (encoder_id && is_h264_hw_encoder(encoder_id) &&
	    (packed_height > VT_H264_MAX_HEIGHT || packed_width > VT_H264_MAX_WIDTH)) {
		return "com.apple.videotoolbox.videoencoder.ave.hevc";
	}
#endif
	return NULL;
}

/* (#3) Exported for Dock: calculate output dimensions with scale applied.
 * Takes raw source dimensions (pre-packing), applies packing layout and scale. */
EXPORT void alpha_packer_calculate_output_dimensions(
	uint32_t src_width, uint32_t src_height, int scale_mode,
	uint32_t *out_width, uint32_t *out_height)
{
	uint32_t packed_width, packed_height;
	get_packed_size(src_width, src_height, &packed_width, &packed_height);
	calculate_scaled_dimensions(packed_width, packed_height,
	                            scale_mode, out_width, out_height);
}

/* ============================================================================
 * Module Entry Points
 * ============================================================================ */

static void frontend_event_callback(enum obs_frontend_event event, void *data)
{
	UNUSED_PARAMETER(data);

	if (event == OBS_FRONTEND_EVENT_FINISHED_LOADING) {
		alpha_packer_create_dock();
	}

	if (event == OBS_FRONTEND_EVENT_PROFILE_CHANGING ||
	    event == OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING) {
		recording_mutex_lock();
		if (g_recording_instance) {
			if (ap_atomic_load_long(&g_recording_instance->recording)) {
				alpha_source_stop_recording(g_recording_instance);
				if (g_recording_instance->output)
					obs_output_force_stop(g_recording_instance->output);
				alpha_source_finish_stop(g_recording_instance);
			}
			if (g_recording_instance->target_source) {
				obs_source_release(g_recording_instance->target_source);
				g_recording_instance->target_source = NULL;
			}
		}
		recording_mutex_unlock();
	}
}

bool obs_module_load(void)
{
	recording_mutex_init();
	obs_register_source(&alpha_packer_filter);
	obs_register_source(&alpha_packer_source);
	obs_register_source(&proxy_source_info);

	obs_frontend_add_event_callback(frontend_event_callback, NULL);

	return true;
}

void obs_module_unload(void)
{
	recording_mutex_lock();
	if (g_recording_instance) {
		if (ap_atomic_load_long(&g_recording_instance->recording)) {
			alpha_source_stop_recording(g_recording_instance);
			if (g_recording_instance->output) {
				obs_output_force_stop(g_recording_instance->output);
			}
		}
		alpha_source_finish_stop(g_recording_instance);

		if (g_recording_instance->target_source)
			obs_source_release(g_recording_instance->target_source);

		obs_enter_graphics();
		if (g_recording_instance->owns_effect)
			gs_effect_destroy(g_recording_instance->effect);
		gs_texrender_destroy(g_recording_instance->texrender);
		gs_texrender_destroy(g_recording_instance->cached_render);
		obs_leave_graphics();

		bfree(g_recording_instance->source_name);
		bfree(g_recording_instance->record_path);
		bfree(g_recording_instance->encoder_id);
		bfree(g_recording_instance);
		g_recording_instance = NULL;
		g_active_source = NULL;
	}
	recording_mutex_unlock();
	recording_mutex_destroy();
}
