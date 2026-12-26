set_encodings("utf-8")
set_runtimes("MT")

add_rules("mode.debug", "mode.release")

add_requires("ffmpeg","raylib","nlohmann_json","spdlog")
add_requires("glfw", "opengl")
add_requires("imgui",{configs={glfw=true,opengl3=true}})
add_requires("glad")

target("win-perf")
    set_kind("headeronly")
    add_includedirs("src/win-perf/", {public = true})
    add_headerfiles("src/win-perf/*.hpp")

target("video-decoder")
    set_license("GPL-3.0")
    set_kind("headeronly")
    add_includedirs("src/video-decoder", {public = true})
    add_headerfiles("src/video-decoder/*.hpp")
    add_packages("ffmpeg","opengl","glad", {public = true})

target("raylib_media_headers")
    set_license("GPL-3.0")
    set_kind("headeronly")
    add_includedirs("src/raylib-media-main/src/", {public = true})
    add_headerfiles("src/raylib-media-main/src/raymedia.h")
    add_packages("raylib", "ffmpeg", {public = true})

target("lumin_headers")
    set_kind("headeronly")
    add_includedirs("src/LuminWallpaper-main/include/", {public = true})
    add_headerfiles("src/LuminWallpaper-main/include/*.h")
    add_syslinks("user32", "gdi32", "dwmapi", {public = true})

target("center_logger")
    set_kind("headeronly")
    add_includedirs("src/center_logger/", {public = true})
    add_headerfiles("src/center_logger/*.hpp")

target("dynamic-wallpaper")
    -- if is_arch("x64") then
    --     add_defines("_AMD64_=1")
    -- elseif is_arch("x86") then
    --     add_defines("_X86_=1")
    -- elseif is_arch("arm64") then
    --     add_defines("_M_ARM64=1", "_ARM64_=1")
    -- end
    set_toolchains("clang")
    set_license("GPL-3.0")
    set_languages("c++20")
    set_encodings("utf-8")
    -- set_policy("check.auto_ignore_flags", false)
    add_packages("imgui","glfw","opengl","nlohmann_json","spdlog")
    add_deps("video-decoder","win-perf", "lumin_headers","center_logger")
    if is_plat("windows") then 
        add_files("src/LuminWallpaper-main/src/platform/windows/*.cpp")
        add_syslinks("advapi32")
    end
    if is_plat("linux") then
        add_files("src/LuminWallpaper-main/src/platform/linux/*.cpp")
    end
    if is_plat("macos") then
        add_files("src/LuminWallpaper-main/src/platform/macos/*.cpp")
    end
    set_kind("binary")
    add_files("src/main/*.cpp")
    add_files("src/video-decoder/*.cpp")
    add_files("src/*.cpp")
    

--
-- If you want to known more usage about xmake, please see https://xmake.io
--
-- ## FAQ
--
-- You can enter the project directory firstly before building project.
--
--   $ cd projectdir
--
-- 1. How to build project?
--
--   $ xmake
--
-- 2. How to configure project?
--
--   $ xmake f -p [macosx|linux|iphoneos ..] -a [x86_64|i386|arm64 ..] -m [debug|release]
--
-- 3. Where is the build output directory?
--
--   The default output directory is `./build` and you can configure the output directory.
--
--   $ xmake f -o outputdir
--   $ xmake
--
-- 4. How to run and debug target after building project?
--
--   $ xmake run [targetname]
--   $ xmake run -d [targetname]
--
-- 5. How to install target to the system directory or other output directory?
--
--   $ xmake install
--   $ xmake install -o installdir
--
-- 6. Add some frequently-used compilation flags in xmake.lua
--
-- @code
--    -- add debug and release modes
--    add_rules("mode.debug", "mode.release")
--
--    -- add macro definition
--    add_defines("NDEBUG", "_GNU_SOURCE=1")
--
--    -- set warning all as error
--    set_warnings("all", "error")
--
--    -- set language: c99, c++11
--    set_languages("c99", "c++11")
--
--    -- set optimization: none, faster, fastest, smallest
--    set_optimize("fastest")
--
--    -- add include search directories
--    add_includedirs("/usr/include", "/usr/local/include")
--
--    -- add link libraries and search directories
--    add_links("tbox")
--    add_linkdirs("/usr/local/lib", "/usr/lib")
--
--    -- add system link libraries
--    add_syslinks("z", "pthread")
--
--    -- add compilation and link flags
--    add_cxflags("-stdnolib", "-fno-strict-aliasing")
--    add_ldflags("-L/usr/local/lib", "-lpthread", {force = true})
--
-- @endcode
--

