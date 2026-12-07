// Run from godot-openxr:
// g++ -std=c++17 -pthread -Isrc tests/frame_interval_test.cpp src/openxr/simula_monado_hud_timing.cpp -o /tmp/frame_interval_test
#include "openxr/simula_monado_hud_timing.h"
#include <cassert>
#include <cmath>

int main() {
	double samples[1024];
	auto read = simula_openxr_debug_monado_hud_read_frame_interval_samples_v1;
	auto start = simula_openxr_debug_monado_hud_mark_frame_start;
	auto active = simula_openxr_debug_monado_hud_set_active;
	start(1000000);
	assert(read(samples, 1024) == 0); // Disabled collection.
	active(1);
	start(1000000);
	assert(read(samples, 1024) == 0); // First start has no predecessor.
	start(17666667);
	active(1); // Reasserting active must not reset the interval.
	start(51000000);
	assert(read(nullptr, 1024) == 0);
	assert(read(samples, 0) == 0);
	assert(read(samples, 1) == 1);
	assert(std::abs(samples[0] - 16.666667) < 1e-9);
	assert(read(samples, 1024) == 1);
	assert(std::abs(samples[0] - 33.333333) < 1e-9);
	assert(read(samples, 1024) == 0);

	// No xrEndFrame calls above: unsubmitted iterations still count. Other
	// queues remain intact when the interval queue is consumed.
	SimulaFramePreparationSample preparation[2];
	assert(simula_openxr_debug_monado_hud_read_frame_preparation_samples_v1(preparation, 2) == 2);
	assert(preparation[0].preparation_ms < 0 && preparation[1].preparation_ms < 0);
	SimulaFrameSubmissionSample submission;
	assert(simula_openxr_debug_monado_hud_read_frame_submission_samples_v1(&submission, 1) == 0);
	start(52000000);
	active(0);
	assert(read(samples, 1024) == 0); // Discard queued data on disable.
	start(90000000);
	active(1);
	start(100000000);
	assert(read(samples, 1024) == 0); // Never bridge a disabled period.
	start(100000000);
	start(99000000);
	assert(read(samples, 1024) == 0); // No zero/negative/underflow interval.
	start(100000000);
	assert(read(samples, 1024) == 1 && samples[0] == 1.0);

	// Overflow discards old samples, never merges several frame intervals.
	uint64_t now = 100000000;
	for (unsigned i = 1; i <= 1030; ++i) {
		now += i * 1000000ULL;
		start(now);
	}
	assert(read(samples, 1024) == 1024);
	assert(samples[0] == 7.0 && samples[1023] == 1030.0);
	assert(read(samples, 1024) == 0);
	active(0);
}
