#pragma once

#include "novacore/animation/AnimationClip.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <span>
#include <sstream>
#include <tuple>
#include <utility>

namespace nemisis::studio {
namespace fs = std::filesystem;
namespace anim = novacore::animation;

struct Revision {
    fs::file_time_type modified{};
    fs::path file;
    std::uintmax_t size{};
    auto operator<=>(const Revision&) const = default;
};

inline Revision revision(const fs::path& file) {
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(file, ec))) return {};
    const auto time = fs::last_write_time(file, ec);
    if (ec) return {};
    const auto size = fs::file_size(file, ec);
    return ec ? Revision{} : Revision{time, file, size};
}

// A save can replace the file or briefly truncate it. Only consider a new
// revision after two identical observations. A failed parse leaves play intact.
class MapWatch {
public:
    void start(const fs::path& file) { current_ = revision(file); }
    bool changed(const Revision& observed) {
        if (observed.file.empty() || !observed.size || observed == current_) {
            pending_ = {};
            return false;
        }
        if (pending_ != observed) {
            pending_ = observed;
            return false;
        }
        current_ = observed;
        pending_ = {};
        return true;
    }
    bool poll(const fs::path& file) {
        const auto now = std::chrono::steady_clock::now();
        if (now < next_) return false;
        next_ = now + std::chrono::milliseconds(400);
        return changed(revision(file));
    }
private:
    Revision current_, pending_;
    std::chrono::steady_clock::time_point next_{};
};

// Studio stores the entire arm pose. The runtime shares a larger skeleton
// with the body. Map by the importer's verified skin indices, never by name.
class ArmTake {
public:
    static bool decode(std::istream& in, const anim::Skeleton& arms,
                       const anim::Skeleton& combined, std::span<const std::size_t> mapping,
                       std::span<const anim::AnimationClip> clips, anim::AnimationClip& out) {
        in.imbue(std::locale::classic());
        std::string tag, id;
        int version{}, rate{};
        std::size_t joints{};
        if (!(in >> tag >> version >> rate >> std::quoted(id) >> joints) || tag != "NOVA_TAKE" ||
            (version != 1 && version != 2) || rate != 30 || id != "chr_project_male1" ||
            !joints || joints != arms.joints.size() || joints != mapping.size()) return false;
        for (std::size_t i = 0; i < joints; ++i) {
            const auto& joint = arms.joints[i];
            std::string name;
            int parent{};
            anim::Transform bind;
            if (!(in >> std::quoted(name) >> parent) || !transform(in, bind) ||
                name != joint.name || parent != joint.parent || !same(bind, joint.bindLocal) ||
                mapping[i] >= combined.joints.size() || combined.joints[mapping[i]].name != name) return false;
        }
        anim::LocalPose source;
        if (version == 2) {
            std::size_t index{};
            float time{};
            std::string name;
            if (!(in >> index >> time >> std::quoted(name)) || index >= clips.size() ||
                clips[index].name != name || !std::isfinite(time) || time < 0 || time > clips[index].duration ||
                !anim::sampleClip(clips[index], combined, time, anim::WrapMode::Clamp, source)) return false;
        }
        int last{}, step{};
        std::size_t count{};
        if (!(in >> last >> step >> count) || last < 1 || last > 1800 || (step != 0 && step != 1) ||
            count < joints || count > 8192) return false;
        anim::AnimationClip take;
        take.name = "Studio first person";
        take.duration = static_cast<float>(last) / 30.F;
        const auto mode = step ? anim::InterpolationMode::Step : anim::InterpolationMode::Linear;
        std::size_t started = 0;
        int previous = -1;
        for (std::size_t k = 0; k < count; ++k) {
            std::size_t i{};
            int frame{};
            anim::Transform value;
            if (!(in >> i >> frame) || i >= joints || frame < 0 || frame > last || !transform(in, value)) return false;
            if (i == started && frame == 0) {
                auto& track = take.tracks.emplace_back(static_cast<anim::JointIndex>(mapping[i]));
                track.translation.interpolation = track.rotation.interpolation = track.scale.interpolation = mode;
                ++started;
            } else if (i + 1 != started || frame <= previous) return false;
            previous = frame;
            auto& track = take.tracks.back();
            const auto& base = version == 2 ? source.joints[mapping[i]] : arms.joints[i].bindLocal;
            if (base.scale.x * value.scale.x <= 0 || base.scale.y * value.scale.y <= 0 ||
                base.scale.z * value.scale.z <= 0) return false;
            const float t = static_cast<float>(frame) / 30.F;
            track.translation.keys.push_back({t, value.translation});
            track.rotation.keys.push_back({t, value.rotation});
            track.scale.keys.push_back({t, value.scale});
        }
        if (started != joints || !(in >> tag) || tag != "END" || !(in >> std::ws).eof() ||
            !anim::validateClip(take, combined).valid()) return false;
        // A captured but untouched joint must keep its locomotion/ADS/IK.
        std::erase_if(take.tracks, [&](const anim::JointTrack& track) {
            const auto& base = version == 2 ? source.joints[track.joint] : combined.joints[track.joint].bindLocal;
            return track.rotation.keys.size() == 1 &&
                same({track.translation.keys.front().value, track.rotation.keys.front().value,
                      track.scale.keys.front().value}, base);
        });
        out = std::move(take);
        return true;
    }

    void refresh(const fs::path& root, const anim::Skeleton& arms, const anim::Skeleton& combined,
                 std::span<const std::size_t> mapping, std::span<const anim::AnimationClip> clips) {
        std::error_code ec;
        std::vector<Revision> files;
        if (fs::is_directory(fs::symlink_status(root, ec))) {
            for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
                if (!it->path().filename().string().starts_with("take-") ||
                    !fs::is_directory(it->symlink_status(ec))) continue;
                auto rev = revision(it->path() / "motion.nct");
                if (rev.size && rev.size <= 4 * 1024 * 1024) files.push_back(std::move(rev));
            }
            if (ec) return;
        } else if (ec && ec != std::errc::no_such_file_or_directory) return;
        std::sort(files.rbegin(), files.rend());
        if (files == seen_) return;
        for (const auto& file : files) {
            if (file == active_) { seen_ = std::move(files); return; }
            std::ifstream input(file.file, std::ios::binary);
            if (!input) continue;
            std::string bytes(static_cast<std::size_t>(file.size), '\0');
            if (!input.read(bytes.data(), static_cast<std::streamsize>(bytes.size())) || revision(file.file) != file) return;
            std::istringstream stream(std::move(bytes));
            anim::AnimationClip next;
            if (!decode(stream, arms, combined, mapping, clips, next)) continue;
            clip_ = std::move(next);
            active_ = file;
            time_ = 0;
            seen_ = std::move(files);
            std::clog << "Studio FPV: " << active_.file << " tracks=" << clip_.tracks.size() << '\n';
            return;
        }
        seen_ = std::move(files);
        if (!active_.file.empty() && revision(active_.file).file.empty()) {
            clip_ = {};
            active_ = {};
            std::clog << "Studio FPV: restored gameplay animation\n";
        }
    }

    bool advance(float dt, const anim::Skeleton& arms, const anim::Skeleton& combined,
                 std::span<const std::size_t> mapping, std::span<const anim::AnimationClip> clips) {
        const auto now = std::chrono::steady_clock::now();
        if (now >= next_) {
            next_ = now + std::chrono::milliseconds(850);
            refresh("StudioClips", arms, combined, mapping, clips);
        }
        if (clip_.tracks.empty()) return false;
        time_ = anim::normalizeSampleTime(time_ + dt, clip_.duration, anim::WrapMode::Loop);
        return true;
    }

    [[nodiscard]] bool keyed(anim::JointIndex joint) const {
        return std::ranges::any_of(clip_.tracks, [joint](const auto& t) { return t.joint == joint; });
    }

    void apply(anim::LocalPose& pose) const {
        applyWhere(pose, [](auto) { return true; });
    }

    void applyWhere(anim::LocalPose& pose, const auto& accept) const {
        for (const auto& track : clip_.tracks) {
            if (!accept(track.joint)) continue;
            auto& joint = pose.joints[track.joint];
            joint.translation = anim::sampleVec3Track(track.translation, time_, joint.translation);
            joint.rotation = anim::sampleQuatTrack(track.rotation, time_, joint.rotation);
            joint.scale = anim::sampleVec3Track(track.scale, time_, joint.scale);
        }
    }
private:
    static bool transform(std::istream& in, anim::Transform& v) {
        auto& t = v.translation;
        auto& q = v.rotation;
        auto& s = v.scale;
        const auto scale = [](float x) { return std::abs(x) >= 0.00001F && std::abs(x) <= 10000.F; };
        return (in >> t.x >> t.y >> t.z >> q.x >> q.y >> q.z >> q.w >> s.x >> s.y >> s.z) &&
            anim::isFinite(t) && anim::isFinite(q) && anim::isFinite(s) &&
            std::max({std::abs(t.x), std::abs(t.y), std::abs(t.z)}) <= 10000.F &&
            scale(s.x) && scale(s.y) && scale(s.z) && std::abs(anim::quaternionLengthSquared(q) - 1.F) < .002F;
    }
    static bool same(const anim::Transform& a, const anim::Transform& b) {
        const auto components = [](const auto& v) {
            return std::tuple{v.translation.x,v.translation.y,v.translation.z,
                v.rotation.x,v.rotation.y,v.rotation.z,v.rotation.w,v.scale.x,v.scale.y,v.scale.z};
        };
        return components(a) == components(b);
    }
    anim::AnimationClip clip_;
    float time_{};
    std::chrono::steady_clock::time_point next_{};
    std::vector<Revision> seen_;
    Revision active_;
};
} // namespace nemisis::studio
