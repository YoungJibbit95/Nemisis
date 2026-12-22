# Poly Haven source-bound index LODs

Cook near meshes with tools/assets/polyhaven/cook.py, then run apply_lods.py with separate near, output and evidence directories. No meshoptimizer library is needed to apply existing recipes. Each compressed recipe is bound to the exact SHA-256 of its near mesh and refuses any different input. The existing static_prop_lods validator checks the complete original structure and near binary prefix and enforces 0.99 silhouette IoU from eight angles at each sampled size.

The production game engine pin parses novacoreIndexLods. Actual GPU rendering, transitions, collision and owner visual acceptance still require validation. Failed initial recipes remain excluded. There are no separate mesh objects or collision proxies in these files.