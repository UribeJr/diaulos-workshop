# Diaulos DS (docs/DIAULOS_DS.md): the fork's own sources, added to upstream's Android targets.
target_sources(diaulos_game PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/battle.c ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/catalog.c
               ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/ko.c
               ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/mini_games.c
               ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/prime_cup.c
               ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/tower.c
               ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/orange.c
               ${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/team_entry.c)
target_sources(diaulos PRIVATE src/port/ds/panel.cpp src/port/ds/services.cpp src/port/ds/tools.cpp
               src/port/ds/ko_notice.cpp src/port/ds/team_link.cpp src/port/ds/mini.cpp src/port/ds/backup.cpp)
target_link_libraries(diaulos PRIVATE log)

# Changes to Fast3D, made to copies in the build tree: libultraship stays as upstream has it. The configuration stops if
# a patched place has changed. Taken over from Stadion DS, whose renderer is the same.
set(ds_original "${CMAKE_CURRENT_SOURCE_DIR}/libultraship/src/fast/interpreter.cpp")
set(ds_sdl_original "${CMAKE_CURRENT_SOURCE_DIR}/libultraship/src/fast/backends/gfx_sdl.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ds_original}" "${ds_sdl_original}")
file(READ "${ds_original}" ds_fast)
function(ds_fast_patch text old new)
  string(FIND "${${text}}" "${old}" ds_pos)
  if(ds_pos EQUAL -1)
    message(FATAL_ERROR "Diaulos DS: review the Fast3D patches. Missing:\n${old}")
  endif()
  string(REPLACE "${old}" "${new}" ds_result "${${text}}")
  set(${text} "${ds_result}" PARENT_SCOPE)
endfunction()
# A scrolling texture moves its tile, and often lets its size drift too (the battle's ground and sky did: one picture
# filled the cache with hundreds of copies). The key holds what the decoders make of
# the tile instead: nothing for IA and I, which never read it, and the trimmed size for RGBA and CI.
string(REGEX MATCHALL "uint32_t tile_w = GetTileSizeFromCoordinates" ds_trims "${ds_fast}")
list(LENGTH ds_trims ds_trim_count)
if(NOT ds_trim_count EQUAL 4) # RGBA16, RGBA32, CI4, CI8
  message(FATAL_ERROR "Diaulos DS: review DsDecodedSize, the Fast3D decoders changed")
endif()
ds_fast_patch(ds_fast "void Interpreter::ImportTextureRgba16(int tile, bool importReplacement) {\n"
"// The size ImportTextureRgba16/Rgba32/Ci4/Ci8 trim an unscaled texture of width x height texels to.
static void DsDecodedSize(uint32_t& width, uint32_t& height, uint32_t tileW, uint32_t tileH, uint32_t maskW,
                          uint32_t maskH, uint32_t cms, uint32_t cmt) {
    const uint32_t loaded = width * height, rendered = tileW * tileH;
    const bool pyramid = rendered > 0 && loaded > rendered && loaded * 8 < rendered * 13;
    const bool wrapS = IsWrappingAxis(maskW, cms, tileW), wrapT = IsWrappingAxis(maskH, cmt, tileH);
    if (maskW != 0 && (1u << maskW) >= tileW && (1u << maskW) < width) width = 1u << maskW;
    if (maskH != 0 && (1u << maskH) >= tileH && (1u << maskH) < height) height = 1u << maskH;
    if (((pyramid && !wrapS) || (cms & G_TX_CLAMP) != 0) && tileW > 0 && tileW < width) width = tileW;
    if (((pyramid && !wrapT) || (cmt & G_TX_CLAMP) != 0) && tileH > 0 && tileH < height) height = tileH;
}

void Interpreter::ImportTextureRgba16(int tile, bool importReplacement) {\n")
ds_fast_patch(ds_fast "            memcpy(bounds, &tt.uls, sizeof bounds); // uls, ult, lrs, lrt\n"
"            memcpy(bounds, &tt.uls, sizeof bounds); // uls, ult, lrs, lrt
            if (lt.tex_flags == 0 && lt.raw_tex_metadata.h_byte_scale == 1 && lt.raw_tex_metadata.v_pixel_scale == 1) {
                bounds[0] = bounds[1] = bounds[2] = bounds[3] = 0;
                if (fmt == G_IM_FMT_RGBA || fmt == G_IM_FMT_CI) {
                    const uint32_t line = GetEffectiveLineSize(lt.line_size_bytes, lt.full_image_line_size_bytes,
                        lt.size_bytes, tt.line_size_bytes * (siz == G_IM_SIZ_32b ? 2 : 1));
                    bounds[0] = line * 2 >> siz; // texels: 4, 8, 16 or 32 bits each
                    bounds[1] = line > 0 ? lt.size_bytes / line : 0;
                    DsDecodedSize(bounds[0], bounds[1], GetTileSizeFromCoordinates(tt.uls, tt.lrs),
                                  GetTileSizeFromCoordinates(tt.ult, tt.lrt), tt.masks, tt.maskt, tt.cms, tt.cmt);
                }
            }\n")
# Time every picture and the swap for the diagnostics.
set(ds_timing "#include \"${CMAKE_CURRENT_SOURCE_DIR}/src/port/ds/frame_timing.h\"\n")
ds_fast_patch(ds_fast "void Interpreter::Run(Gfx* commands, const std::unordered_map<Mtx*, MtxF>& mtx_replacements) {\n"
              "void Interpreter::Run(Gfx* commands, const std::unordered_map<Mtx*, MtxF>& mtx_replacements) {\n    DsTiming::Run dsTiming;\n")
ds_fast_patch(ds_fast "    mWapi->SwapBuffersBegin();" "    DsTiming::rendered();
    if (static unsigned dsPictures = 0; ++dsPictures % 60 == 0) { // (for the diagnostics)
        uint64_t dsBytes = 0;
        for (const auto& [dsKey, dsTexture] : mTextureCache.map)
            dsBytes += 4ull * dsTexture.uploaded_width * dsTexture.uploaded_height;
        DsTiming::textures(mTextureCache.map.size(), dsBytes);
    }
    mWapi->SwapBuffersBegin();")
file(READ "${ds_sdl_original}" ds_sdl)
ds_fast_patch(ds_sdl "    SyncFramerateWithTime();\n    SDL_GL_SwapWindow(mWnd);"
"    const auto dsLimit = DsTiming::Clock::now();
    SyncFramerateWithTime();
    DsTiming::limited(dsLimit);
    const auto dsSwap = DsTiming::Clock::now();
    SDL_GL_SwapWindow(mWnd);
    DsTiming::swapped(dsSwap);")
set(ds_sdl_copy "${CMAKE_CURRENT_BINARY_DIR}/generated/ds_gfx_sdl.cpp")
file(GENERATE OUTPUT "${ds_sdl_copy}" CONTENT "${ds_timing}${ds_sdl}")
set_source_files_properties("${ds_sdl_original}" TARGET_DIRECTORY libultraship PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(libultraship PRIVATE "${ds_sdl_copy}")
set(ds_copy "${CMAKE_CURRENT_BINARY_DIR}/generated/ds_interpreter.cpp")
file(GENERATE OUTPUT "${ds_copy}" CONTENT "${ds_timing}${ds_fast}")
set_source_files_properties("${ds_original}" TARGET_DIRECTORY libultraship PROPERTIES HEADER_FILE_ONLY TRUE)
target_sources(libultraship PRIVATE "${ds_copy}")
