"""Apply or regenerate the two reviewed multi-primitive tree LOD recipes."""

import argparse
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import sys
import tempfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import static_multi_prop_lods as lod
from broadleaf_crown import apply_crown


@dataclass(frozen=True)
class Job:
    name: str
    profile: dict
    near: Path
    near_metadata: dict
    final: Path
    recipe: Path
    evidence: Path
    generation: Path | None


ASSET_ID = re.compile(r'env_botany_[a-z0-9][a-z0-9_]{0,62}')
COOKED_DIRECTORY = Path('assets/generated/botany')


def write_json(path, value):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(value,indent=2)+'\n',encoding='utf-8',newline='\n')


def load_catalogs(paths):
    entries = {}
    for path in paths:
        data = json.loads(path.read_bytes())
        for entry in data if isinstance(data,list) else data['assets']:
            entries[entry['id']] = entry
    return entries


def confined_file(root, relative):
    path = root / relative
    if not path.resolve().is_relative_to(root.resolve()):
        raise ValueError(f'File escapes its declared root: {path}')
    return path


def profile_paths(profiles):
    if not isinstance(profiles, dict) or not profiles:
        raise ValueError('Expected a nonempty profile object')
    paths = {}
    for name, profile in profiles.items():
        if not ASSET_ID.fullmatch(name):
            raise ValueError(f'Invalid tree LOD asset ID: {name}')
        relative = COOKED_DIRECTORY / f'{name}.glb'
        if not isinstance(profile, dict) or profile.get('path') != relative.as_posix():
            raise ValueError(f'Profile path must be {relative.as_posix()}')
        paths[name] = relative
    return paths


def preflight(args, profiles, catalogs):
    paths = profile_paths(profiles)
    selected = args.asset or list(paths)
    if set(selected) - paths.keys() or len(selected) != len(set(selected)):
        raise ValueError('Unknown or repeated tree LOD asset')
    if any(root.resolve() == args.output_root.resolve() for root in args.near_root):
        raise ValueError('Near and output roots must differ')

    inputs = [args.profiles, *args.catalog_source]
    outputs = [args.catalog] if args.catalog else []
    jobs = []
    if args.generate_with:
        inputs.append(args.generate_with)
    for name, relative in paths.items():
        for root in args.near_root:
            near = confined_file(root, relative)
            near_metadata = confined_file(root, relative.with_suffix('.metadata.json'))
            inputs.extend((near, near_metadata))
        if not args.generate_with or name not in selected:
            inputs.append(confined_file(args.recipes, Path(f'{name}.indices.zlib')))

    for name in selected:
        profile = profiles[name]
        relative = paths[name]
        near = next((root/relative for root in args.near_root if (root/relative).is_file()),None)
        if near is None or lod.source_digest(near).hex() != profile['near_sha256']:
            raise ValueError(f'No near source matches the profile hash for {name}')
        near_metadata = json.loads(near.with_suffix('.metadata.json').read_bytes())
        if near_metadata['sha256'] != profile['near_sha256'] or near_metadata['bytes'] != near.stat().st_size:
            raise ValueError(f'Near metadata does not match the pinned GLB: {name}')
        if args.catalog and name not in catalogs:
            raise ValueError(f'No near catalog record for {name}')

        final = confined_file(args.output_root, relative)
        final_metadata = confined_file(args.output_root, relative.with_suffix('.metadata.json'))
        recipe = confined_file(args.recipes, Path(f'{name}.indices.zlib'))
        evidence = confined_file(args.evidence, Path(f'{name}.validation.json'))
        generation = None
        outputs.extend((final, final_metadata, evidence))
        if args.generate_with:
            generation = confined_file(args.evidence, Path(f'{name}.generation.json'))
            outputs.extend((recipe, generation))
        jobs.append(Job(name,profile,near,near_metadata,final,recipe,evidence,generation))

    lod.require_separate_paths(inputs, outputs)
    if args.catalog and args.catalog.exists():
        raise ValueError('Catalog output must be a new file')
    return jobs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--near-root',required=True,type=Path,action='append',help='Repeat for independent near packages')
    parser.add_argument('--output-root',required=True,type=Path)
    parser.add_argument('--evidence',required=True,type=Path)
    parser.add_argument('--recipes',type=Path,default=Path(__file__).with_name('recipes'))
    parser.add_argument('--profiles',type=Path,default=Path(__file__).with_name('profiles.json'))
    parser.add_argument('--generate-with',type=Path,help='Optional meshoptimizer 1.1 shared library')
    parser.add_argument('--asset',action='append',default=[],help='Optional output asset ID')
    parser.add_argument('--catalog-source',type=Path,action='append',default=[])
    parser.add_argument('--catalog',type=Path,help='Write an array of output catalog records to a new file')
    args = parser.parse_args()
    profiles = json.loads(args.profiles.read_bytes())
    catalogs = load_catalogs(args.catalog_source)
    jobs = preflight(args, profiles, catalogs)

    emitted = []
    for job in jobs:
        job.final.parent.mkdir(parents=True,exist_ok=True)
        with tempfile.TemporaryDirectory(dir=job.final.parent) as temp:
            work = Path(temp)
            result = work/job.final.name
            candidate_recipe = job.recipe
            if job.generation is not None:
                candidate_recipe = work/job.recipe.name
                levels = {int(i):values for i,values in job.profile['primitives'].items()}
                generation = lod.generate(job.near,candidate_recipe,args.generate_with,levels,job.profile.get('options',32))
                write_json(job.generation,generation)
            shape = job.profile.get('crown_treatment')
            recipe_output = work/'source_with_lods.glb' if shape else result
            baked_recipe = lod.attach(job.near,recipe_output,candidate_recipe)
            treated_near = work/'treated_near.glb' if shape else job.near
            crown = apply_crown(recipe_output,result,treated_near,shape) if shape else None
            quality = lod.validate(treated_near,result,job.evidence)
            tri = quality['triangles_total']
            reported_primitives = quality['triangles_by_primitive']
            active = {str(i) for i, levels in enumerate(reported_primitives) if levels[0] != levels[1]}
            if active != job.profile['primitives'].keys():
                raise ValueError(f'Recipe primitives do not match profile: {job.name}')
            metadata = dict(job.near_metadata)
            metadata.update(near_sha256=job.profile['near_sha256'],sha256=quality['candidate_sha256'],bytes=result.stat().st_size,
                            lods=[f'{job.name}_lod{i}' for i in range(3)],index_lod_triangles=tri,
                            index_lods={'profile':'tools/assets/tree_lods/profiles.json',
                                        'recipe':f'tools/assets/tree_lods/recipes/{job.recipe.name}',
                                        'recipe_sha256':hashlib.sha256(baked_recipe).hexdigest(),
                                        'near_generated_by':job.near_metadata['generated_by'],
                                        'lod_generated_by':'tools/assets/tree_lods/apply_lods.py',
                                        'mode':'NovaCore projected size; preserved near vertex and material streams',
                                        'triangles_by_primitive':reported_primitives,
                                        'added_index_bin_bytes':quality['added_index_bin_bytes'],
                                        'minimum_scene_iou':min(v['combined_minimum_iou'] for v in quality['projections']),
                                        'minimum_primitive_iou':min(min(v['primitive_minimum_iou'].values()) for v in quality['projections'])})
            if crown:
                metadata.update(near_triangles=tri[0], dimensions_m=crown.pop('dimensions_m'), crown_treatment=crown)
                metadata['index_lods'].update(
                    mode='NovaCore projected size; index recipe followed by broadleaf crown treatment',
                    validation_near_sha256=quality['near_sha256'])
            metadata_path = work/result.with_suffix('.metadata.json').name
            write_json(metadata_path,metadata)
            if job.generation is not None:
                job.recipe.parent.mkdir(parents=True,exist_ok=True)
                with tempfile.TemporaryDirectory(dir=job.recipe.parent) as recipe_temp:
                    pending = Path(recipe_temp) / job.recipe.name
                    pending.write_bytes(baked_recipe)
                    pending.replace(job.recipe)
            result.replace(job.final)
            metadata_path.replace(job.final.with_suffix('.metadata.json'))
        if args.catalog:
            item = dict(catalogs[job.name])
            item['estimated_bytes'] = job.final.stat().st_size
            emitted.append(item)
        print(job.name, tri, metadata['index_lods']['minimum_scene_iou'],metadata['index_lods']['minimum_primitive_iou'],flush=True)
    if args.catalog:
        args.catalog.parent.mkdir(parents=True,exist_ok=True)
        with args.catalog.open('x',encoding='utf-8',newline='\n') as stream:
            json.dump(emitted,stream,indent=2)
            stream.write('\n')


if __name__ == '__main__':
    main()
