# Historical baseline

The pre-migration tree is preserved by the annotated Git tag `archive/cocos2d-x-3.17` at commit `23bcc8e76de6dadd086ddddc519a3c898c86089a`.

That snapshot contains the vendored Cocos2d-x 3.17 engine, the retired Firebase and FMOD runtime SDKs, encrypted runtime resources, and the legacy generated projects. They were deliberately removed from the active tree after the tag was created.

The surviving authored material remains outside the packaged `Content/` directory:

- `xDesign/`: original artboards and editable artwork
- `xFmod/`: the FMOD Studio project and source recording
- `xScripts/`: original plist scene, particle, and localization sources
- `xTexturePacker/`: TexturePacker projects and source imagery
- `xTmx/`: all original TMX maps and tileset sources

The original artboards are the best surviving screen reference because the historical macOS target no longer compiles against current Apple SDKs. Their dark-to-teal palette, geometric glyphs, infinity mark, Llumas, and Llurkers inform the Luminous Labyrinth redesign.
