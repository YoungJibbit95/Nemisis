#pragma once
#include "nemisis/assets/DevAssetBindings.hpp"
#include "nemisis/world/AuthoredWorld.hpp"
#include "nemisis/world/StudioPlaytestProfile.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace nemisis::world {
// A single-use startup handoff. Interactive map reloads after launch use the
// normal file watcher. The first world and catalog are never loaded twice.
struct CheckedPlaytest {
    dev::GreyboxWorld world;
    assets::GameAssetCatalog catalog;
    assets::DevAssetBindings bindings;
    assets::DevAssetBindingSummary summary;
};

inline void checkNysaModels(CheckedPlaytest& checked) {
    const auto& scene=checked.world;
    const auto& map=dev::nysaPrototype();
    const auto bind=[&](std::string_view id,const std::string& object) {
        if (checked.bindings.meshCatalog().findByAssetId(id)) return;
        const auto* asset=checked.catalog.find(id);
        if (!asset) throw std::runtime_error(object+": missing catalog model "+std::string(id));
        const std::array<std::string_view,1> ids{id};
        const auto batch=checked.bindings.bindMissingAssets(checked.catalog,ids,".");
        if (!batch.ready()) throw std::runtime_error(object+" / "+std::string(id)+" ("+
            asset->cookedPath.generic_string()+"): "+(batch.errors.empty()?"incomplete model":batch.errors.front()));
        checked.summary.include(batch);
    };
    bind(map.core,"nysa.layer.core");
    bind(map.detail,"nysa.layer.detail");
    for (std::size_t i=0;i<scene.models.size();++i) {
        const auto label="nysa.model."+std::to_string(i+1);
        bind(scene.models[i].nearAsset,label);
        bind(scene.models[i].farAsset,label);
    }
    if (!scene.propPositions.empty()) {
        bind(map.propNear,"nysa.prop.1");
        bind(map.propFar,"nysa.prop.1");
    }
    for (auto id:{map.sky,map.nightSky,map.nightFixtures,map.atmosphere,dev::kNysaInterceptorAsset})
        if (checked.catalog.find(id)) bind(id,"Nysa");
}

// Runs in the selected executable before GameApp, SDL, audio or graphics.
// The parent can withhold permission or disconnect at any time during loading.
inline CheckedPlaytest checkStudioPlaytest(const std::filesystem::path& path,
                                          std::istream& commands,std::ostream& replies) {
    namespace protocol=novacore::editor::project_playtest;
    std::string mapBytes,catalogBytes;
    if (!protocol::read(path,protocol::mapLimit,mapBytes))
        throw std::runtime_error("Cannot read saved map (maximum 64 MiB): "+path.string());
    if (!protocol::read(protocol::catalog,protocol::catalogLimit,catalogBytes))
        throw std::runtime_error(std::string("Cannot read ")+protocol::catalog);
    CheckedPlaytest checked;
    const auto loaded=checked.catalog.loadFromJson(protocol::catalog);
    if (!loaded.ok()) throw std::runtime_error(std::string(protocol::catalog)+": "+loaded.errors.front());
    if (checked.catalog.name()!="nemisis_core_assets")
        throw std::runtime_error(std::string(protocol::catalog)+": expected nemisis_core_assets, found "+
                                 std::string(checked.catalog.name()));
    if (path.extension()==".map") {
        checked.world=dev::loadPrototypeWorld(dev::nysaPrototype(),path);
        if (auto error=loadStudioMeshInstances(checked.world.studioObjects,checked.catalog,checked.world.authoredMeshes))
            throw std::runtime_error(*error);
        checkNysaModels(checked);
    } else {
        if (auto error=loadAuthoredWorld(path,checked.catalog,checked.world)) throw std::runtime_error(*error);
        if (checked.world.id=="aurelia-relief-study")
            throw std::runtime_error("Aurelia Relief lacks terrain collision. Open aurelia-study for Play Map.");
    }
    const auto confirmInputs=[&] {
        std::string current;
        if (!protocol::read(path,protocol::mapLimit,current)||current!=mapBytes)
            throw std::runtime_error("Map changed during validation. Reload or save a new copy: "+path.string());
        if (!protocol::read(protocol::catalog,protocol::catalogLimit,current)||current!=catalogBytes)
            throw std::runtime_error(std::string("Catalog changed during validation: ")+protocol::catalog);
    };
    confirmInputs();
    replies<<"NOVACORE_PLAY_MAP_READY_1 nemisis "<<protocol::revision(mapBytes)<<' '
           <<protocol::revision(catalogBytes)<<std::endl;
    std::string decision;
    if (!std::getline(commands,decision)||decision!="PLAY") throw std::runtime_error("Studio cancelled Play Map.");
    confirmInputs();
    replies<<"NOVACORE_PLAY_MAP_ACCEPTED_1"<<std::endl;
    return checked;
}
} // namespace nemisis::world
