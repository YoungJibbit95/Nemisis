#pragma once

#include <cmath>
#include <cstddef>

namespace nemisis::player::pose_detail {

// Anatomical values, independent of joint-local axes. Flexion is positive
// from straight. Lift and yaw are centred on the stride mean. Positive yaw
// advances the right side (+Y up, +Z forward, -X right in model space).
struct RecordedGait final {
    float leftKneeDegrees;
    float rightKneeDegrees;
    float leftContact;
    float rightContact;
    float pelvisLiftMeters;
    float pelvisYawDegrees;
    float chestYawDegrees; // Shoulder line in model space, not relative to the pelvis.
};

template<std::size_t count>
[[nodiscard]] inline RecordedGait sampleGait(const RecordedGait (&cycle)[count], float phase) noexcept {
    if (!std::isfinite(phase)) {
        phase = 0.0F;
    }
    const float frame = (phase - std::floor(phase)) * static_cast<float>(count);
    const auto index = static_cast<std::size_t>(frame);
    const float t = frame - static_cast<float>(index);

    // Periodic monotone Hermite interpolation keeps support in [0,1] and
    // keeps the first derivative continuous even at the stride boundary.
    const auto slope = [](float a, float b) {
        return a * b > 0.0F ? (2.0F * a * b) / (a + b) : 0.0F;
    };
    const auto sample = [&](float RecordedGait::*field) {
        const float a = cycle[(index + count - 1) % count].*field;
        const float b = cycle[index % count].*field;
        const float c = cycle[(index + 1) % count].*field;
        const float d = cycle[(index + 2) % count].*field;
        const float delta = c - b;
        const float start = slope(b - a, delta);
        const float end = slope(delta, d - c);
        return b + t * (start + t * ((3.0F * delta - 2.0F * start - end)
                                    + t * (start + end - 2.0F * delta)));
    };
    return {sample(&RecordedGait::leftKneeDegrees), sample(&RecordedGait::rightKneeDegrees),
            sample(&RecordedGait::leftContact), sample(&RecordedGait::rightContact),
            sample(&RecordedGait::pelvisLiftMeters), sample(&RecordedGait::pelvisYawDegrees),
            sample(&RecordedGait::chestYawDegrees)};
}

// One cycle from left strike (0) through right strike (0.5). Support
// weights are cues for blending. The runtime keeps its world-space plants.
[[nodiscard]] inline RecordedGait recordedGait(float phase) noexcept {
    // The 100STYLE Dataset - Ian Mason, https://www.ianxmason.com/100style/
    // CC BY 4.0, https://creativecommons.org/licenses/by/4.0/
    // Derived in-place FK profiles. See tools/animation/r55_gait/bake.py.
    static constexpr RecordedGait cycle[] = {
        // BEGIN Neutral_FW
        {8.7263F, 21.7769F, 0.7500F, 1.0000F, -0.008305F, -3.6853F, 1.8989F},
        {11.3845F, 31.2698F, 1.0000F, 1.0000F, -0.007304F, -4.5197F, 1.2971F},
        {13.9629F, 39.1728F, 1.0000F, 1.0000F, -0.006614F, -4.8756F, 1.1394F},
        {14.4201F, 46.9851F, 1.0000F, 0.2500F, -0.004325F, -4.7511F, 0.7553F},
        {14.4397F, 53.7567F, 1.0000F, 0.0000F, -0.001460F, -4.4822F, 0.2644F},
        {14.2938F, 59.1663F, 1.0000F, 0.0000F, 0.001706F, -4.1567F, -0.3032F},
        {13.7698F, 63.0936F, 1.0000F, 0.0000F, 0.004968F, -3.8601F, -0.9034F},
        {12.5512F, 64.5109F, 1.0000F, 0.0000F, 0.008442F, -3.4248F, -1.5330F},
        {10.7564F, 63.2577F, 1.0000F, 0.0000F, 0.011783F, -2.8236F, -2.1596F},
        {9.2354F, 59.8550F, 1.0000F, 0.0000F, 0.013642F, -2.0802F, -2.6783F},
        {7.7957F, 53.9847F, 1.0000F, 0.0000F, 0.014365F, -1.3918F, -3.0884F},
        {6.5059F, 45.7372F, 1.0000F, 0.0000F, 0.013954F, -0.7863F, -3.3870F},
        {5.7242F, 35.6476F, 1.0000F, 0.0000F, 0.012262F, -0.1653F, -3.5866F},
        {5.1160F, 24.2242F, 1.0000F, 0.0000F, 0.009527F, 0.4807F, -3.6387F},
        {4.7399F, 12.7491F, 1.0000F, 0.0000F, 0.005838F, 1.1272F, -3.5498F},
        {5.0543F, 4.6901F, 1.0000F, 0.0000F, 0.001117F, 1.6930F, -3.3792F},
        {6.2354F, 1.6005F, 1.0000F, 0.0000F, -0.003491F, 1.9959F, -3.1985F},
        {8.3385F, 3.3748F, 1.0000F, 0.0000F, -0.007678F, 2.1364F, -3.0374F},
        {11.2306F, 8.2593F, 1.0000F, 0.0000F, -0.011711F, 2.7640F, -2.9442F},
        {15.3909F, 11.0630F, 1.0000F, 0.0000F, -0.014238F, 3.3353F, -2.7548F},
        {21.0094F, 11.4937F, 1.0000F, 0.7500F, -0.015046F, 3.6099F, -2.4501F},
        {28.1896F, 14.4212F, 1.0000F, 1.0000F, -0.014745F, 2.9909F, -2.1363F},
        {36.4762F, 16.2280F, 1.0000F, 1.0000F, -0.013157F, 2.6843F, -1.7100F},
        {45.2162F, 16.4069F, 0.7875F, 1.0000F, -0.010472F, 2.8584F, -1.1480F},
        {52.4310F, 16.5422F, 0.0500F, 1.0000F, -0.007705F, 2.7583F, -0.4371F},
        {58.2101F, 16.4547F, 0.0000F, 1.0000F, -0.004596F, 2.6247F, 0.3646F},
        {62.3970F, 16.0734F, 0.0000F, 1.0000F, -0.001158F, 2.5380F, 1.2095F},
        {64.4258F, 15.0789F, 0.0000F, 1.0000F, 0.002120F, 2.4778F, 2.0040F},
        {64.0289F, 13.7423F, 0.0000F, 1.0000F, 0.005071F, 2.3004F, 2.6551F},
        {61.0308F, 12.2863F, 0.0000F, 1.0000F, 0.007514F, 1.9259F, 3.1027F},
        {55.6318F, 10.9209F, 0.0000F, 1.0000F, 0.008947F, 1.5236F, 3.3879F},
        {48.1119F, 9.7979F, 0.0000F, 1.0000F, 0.009353F, 1.1469F, 3.5526F},
        {38.7489F, 9.0539F, 0.0000F, 1.0000F, 0.008750F, 0.8402F, 3.6367F},
        {27.6441F, 8.6518F, 0.0000F, 1.0000F, 0.007221F, 0.5928F, 3.6289F},
        {16.4498F, 8.4726F, 0.0000F, 1.0000F, 0.004835F, 0.3584F, 3.5408F},
        {7.4642F, 8.3389F, 0.0000F, 1.0000F, 0.001662F, 0.0670F, 3.3889F},
        {2.1486F, 8.8920F, 0.0000F, 1.0000F, -0.001608F, -0.1549F, 3.2459F},
        {0.8299F, 10.2700F, 0.0000F, 1.0000F, -0.004592F, -0.4426F, 3.1253F},
        {3.9068F, 12.5509F, 0.0000F, 1.0000F, -0.006754F, -1.1366F, 3.0468F},
        {6.5113F, 15.4697F, 0.0125F, 1.0000F, -0.008114F, -2.0934F, 2.7789F},
        // END Neutral_FW
    };
    return sampleGait(cycle, phase);
}

} // namespace nemisis::player::pose_detail
