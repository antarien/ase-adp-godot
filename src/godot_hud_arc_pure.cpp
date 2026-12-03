/**
 * ASE GODOT ADAPTER - HUD ARC, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_arc_pure.cpp
 * @brief       The turn of a ring, the fade of its ends and the names of the codes, see godot_hud_arc_pure.hpp
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-25
 * @modified    2026-12-03
 * @version     00.00.28.00031 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_arc_pure.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace ase::adp::godot {

namespace {

/** One kind of the register: its name and where its code stands in the codes of the calendar. */
struct KindSlot {
    const char* name;
    double VivariumEventCodeView::*code;
};

constexpr KindSlot kKinds[] = {
    {GODOT_ARC_KIND_PERIOD, &VivariumEventCodeView::period},
    {GODOT_ARC_KIND_DAWN, &VivariumEventCodeView::dawn},
    {GODOT_ARC_KIND_DUSK, &VivariumEventCodeView::dusk},
    {GODOT_ARC_KIND_MOONRISE, &VivariumEventCodeView::moonrise},
    {GODOT_ARC_KIND_HUNT, &VivariumEventCodeView::hunt},
    {GODOT_ARC_KIND_FULLMOON, &VivariumEventCodeView::fullmoon},
    {GODOT_ARC_KIND_CONJ, &VivariumEventCodeView::conj},
    {GODOT_ARC_KIND_ECLIPSE, &VivariumEventCodeView::eclipse},
    {GODOT_ARC_KIND_STAGE, &VivariumEventCodeView::stage},
    {GODOT_ARC_KIND_SEASON, &VivariumEventCodeView::season},
    {GODOT_ARC_KIND_VECTUM, &VivariumEventCodeView::vectum},
    {GODOT_ARC_KIND_ARCTURUS, &VivariumEventCodeView::arcturus},
    {GODOT_ARC_KIND_ANTARES, &VivariumEventCodeView::antares},
    {GODOT_ARC_KIND_CONJ_GREAT, &VivariumEventCodeView::conj_great},
    {GODOT_ARC_KIND_TUMBRAE, &VivariumEventCodeView::tumbrae},
    {GODOT_ARC_KIND_LUNBREX, &VivariumEventCodeView::lunbrex}};

constexpr double VivariumEventCodeView::*kRings[GODOT_ARC_RINGS] = {
    &VivariumEventCodeView::ring_day, &VivariumEventCodeView::ring_lun, &VivariumEventCodeView::ring_year};

}  // namespace

double arc_disc_angle(double share, double now, double half_deg) {
    return (share - now) * half_deg;
}

double arc_ring_angle(double degrees) {
    return GODOT_RING_TURN_DEG * static_cast<double>(GODOT_HALF) - degrees;
}

double arc_word_clear(double turned, const std::vector<ArcSpan>& spans) {
    double low = turned;
    double high = turned;
    bool blocked = false;
    // One pass per span at most: each pass that grows the block takes in at least one span it did not hold.
    for (size_t pass = 0; pass <= spans.size(); ++pass) {
        bool grown = false;
        for (const ArcSpan& span : spans) {
            if (span.first >= high || span.last <= low) {
                continue;  // the word clears this mark, or the span stands outside the block found so far
            }
            if (span.first < low) {
                low = span.first;
                grown = true;
            }
            if (span.last > high) {
                high = span.last;
                grown = true;
            }
            blocked = true;
        }
        if (!grown) {
            break;
        }
    }
    if (!blocked) {
        return turned;
    }
    return turned - low <= high - turned ? low : high;
}

double arc_fade_opacity(const ArcFadeStops& stops, double place) {
    if (place <= stops.at[0]) {
        return stops.alpha[0];
    }
    for (uint32_t stop = 1u; stop < GODOT_ARC_FADE_STOPS; ++stop) {
        if (place <= stops.at[stop]) {
            const double run = stops.at[stop] - stops.at[stop - 1u];
            const double along = run > 0.0 ? (place - stops.at[stop - 1u]) / run : 0.0;
            return stops.alpha[stop - 1u] + (stops.alpha[stop] - stops.alpha[stop - 1u]) * along;
        }
    }
    return stops.alpha[GODOT_ARC_FADE_STOPS - 1u];
}

ArcKeep arc_rate_keep(double rate_x, double rate_y, double size, double clear, double frame_w) {
    ArcKeep keep;
    keep.left = rate_x - clear;
    keep.top = rate_y - size - clear;
    keep.right = frame_w + clear;
    keep.bottom = rate_y + size + clear;
    return keep;
}

ArcRingEnd arc_ring_end(double cx, double cy, double radius, double frame_w, const ArcKeep& keep, double step) {
    ArcRingEnd end;
    if (!(step > 0.0) || !(radius > 0.0)) {
        return end;
    }
    // the room on the left of the centre that answers the keep on its right: a ring ending alike on both sides
    // stops at whichever of the two it reaches first
    const double other_left = cx * 2.0 - keep.right;
    const double other_right = cx * 2.0 - keep.left;
    for (double dx = 0.0; dx < radius; dx += step) {
        const double y = cy + static_cast<double>(ase::math::sqrt(static_cast<float>(radius * radius - dx * dx)));
        const double right = cx + dx;
        const double left = cx - dx;
        if (y < 0.0 || right > frame_w || left < 0.0) {
            end.half = dx;
            return end;
        }
        const bool row = y >= keep.top && y <= keep.bottom;
        if (row && ((right >= keep.left && right <= keep.right) || (left >= other_left && left <= other_right))) {
            // the ring ends at the last step that still lay outside the room, never on the first one inside it: the
            // room already carries the clear of 10 lg before 1c, and a ring standing in it shares its area (T05 rate
            // free, run 20261202-082552: the day ring ended at y 24.99 against the room's lower edge 25)
            end.half = dx >= step ? dx - step : 0.0;
            end.kept = true;
            return end;
        }
    }
    end.half = radius;
    return end;
}

double arc_end_opacity(const ArcRingEnd& end, double cx, double fade, double x) {
    if (!end.kept || !(end.half > 0.0)) {
        return 1.0;
    }
    const double reach = ase::math::abs(x - cx);
    const double from = end.half * (1.0 - fade);
    if (reach <= from) {
        return 1.0;
    }
    if (reach >= end.half || !(end.half > from)) {
        return 0.0;
    }
    return (end.half - reach) / (end.half - from);
}

const char* arc_kind_name(const VivariumEventCodeView& codes, double code) {
    if (!codes.known) {
        return nullptr;
    }
    for (const KindSlot& slot : kKinds) {
        if (codes.*(slot.code) == code) {
            return slot.name;
        }
    }
    return nullptr;
}

bool arc_kind_code(const VivariumEventCodeView& codes, const char* name, double& code) {
    if (!codes.known || name == nullptr) {
        return false;
    }
    for (const KindSlot& slot : kKinds) {
        if (std::strcmp(slot.name, name) == 0) {
            code = codes.*(slot.code);
            return true;
        }
    }
    return false;
}

namespace {

/** The SURA date of the clock record into the frame. */
void fill_date(const VivariumClockView& clock, SkyArcFrame& out) {
    out.period = clock.period;
    out.year = clock.year;
    out.epoch = clock.epoch;
    out.cycle = clock.cycle;
    out.month = clock.month;
    out.month_day = clock.month_day;
    out.hour = clock.hour;
}

/** The occurrences of the set onto their rings; false when one names a kind or ring no code names. */
bool fill_signs(const VivariumAlmanacView& almanac, const VivariumEventCodeView& codes, SkyArcFrame& out) {
    bool named = true;
    for (const VivariumOccurrenceView& occurrence : almanac.occurrences) {
        const char* kind = arc_kind_name(codes, occurrence.kind);
        uint32_t ring = 0u;
        if (kind == nullptr || !arc_ring_index(codes, occurrence.ring, ring)) {
            named = false;
            continue;
        }
        ArcSignFrame sign;
        sign.kind = kind;
        sign.body = occurrence.body;
        sign.share = occurrence.share;
        sign.span = occurrence.span;
        out.rings[ring].signs.push_back(sign);
    }
    return named;
}

/** The next event of `arc` by name; false when its kind is none of the codes. Empty while none is named. */
bool fill_next(const VivariumArcView& arc, const VivariumEventCodeView& codes, SkyArcFrame& out) {
    out.next_body = arc.next_body;
    out.next_in_h = arc.next_in_h;
    out.next_in_d = arc.next_in_d;
    out.next_kind.clear();
    if (!codes.known || arc.next_kind == codes.none || arc.next_in_h < 0.0) {
        return true;
    }
    const char* kind = arc_kind_name(codes, arc.next_kind);
    if (kind == nullptr) {
        return false;
    }
    out.next_kind = kind;
    return true;
}

}  // namespace

ArcGaps arc_bridge(const VivariumArcView& arc, const VivariumAlmanacView& almanac, const VivariumEventCodeView& codes,
                   const VivariumClockView& clock, const ArcMockup& mockup, VivariumArcView& paired, SkyArcFrame& out) {
    ArcGaps gaps;
    gaps.arc = !arc.known;
    gaps.almanac = !almanac.known;
    gaps.codes = !codes.known;
    out = SkyArcFrame{};
    fill_date(clock, out);
    if (!arc.known) {
        out.rings[GODOT_ARC_SLOT_DAY].now = mockup.day_now;
        out.rings[GODOT_ARC_SLOT_LUN].now = mockup.lun_now;
        out.rings[GODOT_ARC_SLOT_YEAR].now = mockup.year_now;
        out.next_kind = mockup.next_kind;
        out.next_in_h = mockup.next_in_h;
        out.next_in_d = mockup.next_in_d;
        return gaps;
    }
    const bool set = almanac.known && codes.known;
    const bool agree = set && almanac.seq == arc.seq;
    if (agree) {
        paired = arc;
    }
    // While the arc's number is not the held set's, the pair that agreed stands: anchor and occurrences of one state.
    const VivariumArcView& shown = !set || agree || !paired.known ? arc : paired;
    out.rings[GODOT_ARC_SLOT_DAY].now = shown.day_now;
    out.rings[GODOT_ARC_SLOT_LUN].now = shown.lun_now;
    out.rings[GODOT_ARC_SLOT_YEAR].now = shown.year_now;
    bool named = fill_next(shown, codes, out);
    if (set && (agree || paired.known)) {
        out.seq = static_cast<uint64_t>(almanac.seq) + 1u;
        named = fill_signs(almanac, codes, out) && named;
    }
    gaps.unnamed = !named;
    return gaps;
}

bool arc_ring_index(const VivariumEventCodeView& codes, double code, uint32_t& index) {
    if (!codes.known) {
        return false;
    }
    for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
        if (codes.*(kRings[ring]) == code) {
            index = ring;
            return true;
        }
    }
    return false;
}

namespace {

// The value at `share` of the sorted values, nearest rank (vivarium_acceptance.py arc_percentile); 0 for none.
double now_percentile(std::vector<double> values, double share) {
    if (values.empty()) {
        return 0.0;
    }
    std::sort(values.begin(), values.end());
    const double rank = share * static_cast<double>(values.size() - 1u);
    return values[static_cast<std::size_t>(rank + 0.5)];
}

// The steps of one ring of the window: count, spread, frames without gain, rewinds and steps above twice the median.
ArcNowSteps now_steps(const std::vector<double>& steps) {
    ArcNowSteps out;
    out.count = static_cast<uint32_t>(steps.size());
    if (steps.empty()) {
        return out;
    }
    std::vector<double> gains;
    out.min = steps.front();
    out.max = steps.front();
    for (const double step : steps) {
        out.min = ase::math::min(out.min, step);
        out.max = ase::math::max(out.max, step);
        out.still += step == 0.0 ? 1u : 0u;
        out.rewinds += step < 0.0 ? 1u : 0u;
        if (step > 0.0) {
            gains.push_back(step);
        }
    }
    out.p50 = now_percentile(gains, 0.5);
    for (const double step : steps) {
        out.large += !gains.empty() && step > GODOT_ARC_STEP_LARGE_SHARE * out.p50 ? 1u : 0u;
    }
    return out;
}

// The line of the window as it stands, written for `why`.
ArcNowLine now_line(const ArcNowWindow& window, const char* why) {
    ArcNowLine out = window.line;
    out.why = why;
    out.gaps = static_cast<uint32_t>(window.frame_ms.size());
    out.frame_p50_ms = now_percentile(window.frame_ms, 0.5);
    out.frame_p95_ms = now_percentile(window.frame_ms, 0.95);
    out.frame_max_ms = now_percentile(window.frame_ms, 1.0);
    out.frame_sum_ms = 0.0;
    for (const double interval : window.frame_ms) {
        out.frame_sum_ms += interval;
    }
    out.cpu_frames = static_cast<uint32_t>(window.cpu_usec.size());
    out.cpu_p50_usec = now_percentile(window.cpu_usec, 0.5);
    out.cpu_p95_usec = now_percentile(window.cpu_usec, 0.95);
    out.cpu_max_usec = now_percentile(window.cpu_usec, 1.0);
    for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
        out.steps[ring] = now_steps(window.steps[ring]);
    }
    return out;
}

// Writes the window into `out` and empties it; the last frame stays as the base of the next step and interval.
void now_close(ArcNowWindow& window, const char* why, std::vector<ArcNowLine>& out) {
    out.push_back(now_line(window, why));
    window.line = ArcNowLine();
    window.frame_ms.clear();
    window.cpu_usec.clear();
    for (std::vector<double>& steps : window.steps) {
        steps.clear();
    }
}

}  // namespace

void arc_now_fold(ArcNowWindow& window, const SkyArcFrame& now, uint64_t wall_usec, std::vector<ArcNowLine>& out) {
    const bool changed = window.drawn && (now.seq != window.last_seq || now.still != window.last_still);
    if (changed && window.line.frames > 0u) {
        now_close(window, GODOT_ARC_NOW_END, out);
    }
    if (window.line.frames == 0u) {
        window.line.seq = now.seq;
        window.line.still = now.still;
        window.line.first_t = now.elapsed;
        window.begun_usec = wall_usec;
        for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
            window.line.first[ring] = now.rings[ring].now;
        }
    }
    if (window.drawn && wall_usec >= window.last_usec) {
        window.frame_ms.push_back(static_cast<double>(wall_usec - window.last_usec) / 1000.0);
    }
    for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
        if (window.drawn && now.seq == window.last_seq) {
            window.steps[ring].push_back(now.rings[ring].now - window.last_shares[ring]);
        }
        window.line.last[ring] = now.rings[ring].now;
        window.last_shares[ring] = now.rings[ring].now;
    }
    window.line.last_t = now.elapsed;
    ++window.line.frames;
    const bool enter = !window.drawn || changed;
    window.drawn = true;
    window.last_usec = wall_usec;
    window.last_seq = now.seq;
    window.last_still = now.still;
    if (enter) {
        out.push_back(now_line(window, GODOT_ARC_NOW_ENTER));
    }
}

void arc_now_cpu(ArcNowWindow& window, uint64_t cpu_usec, uint64_t window_usec, std::vector<ArcNowLine>& out) {
    if (window.line.frames == 0u) {
        return;
    }
    window.cpu_usec.push_back(static_cast<double>(cpu_usec));
    // A window closes on the wall clock only once a ring stepped in it (B1810): a window whose rings all stood still
    // would repeat the shares of the line before (52 of 622 lines in the window run 20261203-093815, and one every
    // half second through a pause). It stays open, counting its frames and still steps, until a ring moves again
    // and the next time check closes it, or a new set or stillness ends it (arc_now_fold).
    bool moved = false;
    for (const std::vector<double>& steps : window.steps) {
        for (const double step : steps) {
            moved = moved || step != 0.0;
        }
    }
    if (moved && window.last_usec - window.begun_usec >= window_usec) {
        now_close(window, GODOT_ARC_NOW_WINDOW, out);
    }
}

}  // namespace ase::adp::godot
