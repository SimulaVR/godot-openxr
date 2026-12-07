#ifndef SIMULA_MONADO_HUD_TIMING_H
#define SIMULA_MONADO_HUD_TIMING_H

#include <stdint.h>

#if defined(_WIN32)
#define SIMULA_OPENXR_EXPORT __declspec(dllexport)
#else
#define SIMULA_OPENXR_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SimulaOpenXRFrameTimingSample {
	uint64_t sample_id;
	double godot_frame_start_to_xr_wait_frame_ms;
	double xr_wait_frame_ms;
} SimulaOpenXRFrameTimingSample;

// Separate, versioned ABI: the original pre-wait/GC sample stream stays unchanged.
// Negative values mean unavailable (e.g. preparation without a rendered XR frame).
typedef struct SimulaFramePreparationSample {
	double preparation_ms;
} SimulaFramePreparationSample;

SIMULA_OPENXR_EXPORT uint32_t simula_openxr_debug_monado_hud_read_frame_preparation_samples_v1(
		SimulaFramePreparationSample *out_samples, uint32_t max_samples);

// Every consecutive Godot frame start, whether or not it submits an XR frame.
// Independent FIFO of elapsed milliseconds, published at the second start.
// No interval spans a HUD activation/deactivation boundary.
SIMULA_OPENXR_EXPORT uint32_t simula_openxr_debug_monado_hud_read_frame_interval_samples_v1(
		double *out_samples, uint32_t max_samples);

// Successful, rendered xrEndFrame calls, published immediately on return.
// Independent stream: draining it does not consume the preparation/pre-wait data.
// *_ns timestamps use the bridge clock (CLOCK_MONOTONIC on Linux). The submitted
// display time is a correlation key, NOT actual presentation feedback or a unique
// Monado frame ID. Match it with the xrEndFrame interval and runtime session data.
typedef struct SimulaFrameSubmissionSample {
	uint64_t sample_id; // Process-local sequence; not reset when HUD collection toggles.
	uint64_t godot_frame_start_ns;
	uint64_t xr_end_frame_begin_ns;
	uint64_t xr_end_frame_end_ns;
	int64_t display_time_xr; // Original XrFrameEndInfo.displayTime, in the XrTime domain.
	uint64_t display_time_monotonic_ns; // 0 when time conversion is unavailable/failed.
} SimulaFrameSubmissionSample;

SIMULA_OPENXR_EXPORT uint32_t simula_openxr_debug_monado_hud_read_frame_submission_samples_v1(
		SimulaFrameSubmissionSample *out_samples, uint32_t max_samples);

SIMULA_OPENXR_EXPORT void simula_openxr_debug_monado_hud_set_active(int active);
SIMULA_OPENXR_EXPORT void simula_openxr_debug_monado_hud_mark_godot_frame_start_now(void);
SIMULA_OPENXR_EXPORT uint32_t simula_openxr_debug_monado_hud_read_samples(
		SimulaOpenXRFrameTimingSample *out_samples,
		uint32_t max_samples);

#ifdef __cplusplus
}

// Explicit timestamps also allow deterministic tests of frame association.
void simula_openxr_debug_monado_hud_mark_frame_start(uint64_t now_ns);
void simula_openxr_debug_monado_hud_begin_xr_frame(uint64_t frame_start_ns);
void simula_openxr_debug_monado_hud_end_xr_frame(uint64_t now_ns, bool rendered,
		uint64_t end_frame_begin_ns, int64_t display_time_xr, uint64_t display_time_monotonic_ns);
bool simula_openxr_debug_monado_hud_is_active();
uint64_t simula_openxr_debug_monado_hud_now_ns();
uint64_t simula_openxr_debug_monado_hud_valid_godot_frame_start_ns(uint64_t before_xr_wait_frame_ns);
void simula_openxr_debug_monado_hud_record_sample(double godot_frame_start_to_xr_wait_frame_ms, double xr_wait_frame_ms);
#endif

#endif // SIMULA_MONADO_HUD_TIMING_H
