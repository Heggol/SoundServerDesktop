workspace "SoundServerDesktop"
    architecture "x86_64"
    startproject "SoundServerDesktop"

    configurations
    {
        "Debug",
        "Release"
    }

    flags
    {
        "MultiProcessorCompile"
    }

outputdir = "%{cfg.buildcfg}-%{cfg.system}-%{cfg.architecture}"

include "Dependencies.lua"

require "vendor/premake/modules/ecc/ecc"

project "SoundServerDesktop"
    location "."
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++17"
    staticruntime "on"

    targetdir ("bin/" .. outputdir .. "/%{prj.name}")
    objdir ("bin-int/" .. outputdir .. "/%{prj.name}")

    files
    {
        "src/**.h",
        "src/**.cpp",
        "src/**.hpp",
        "vendor/miniaudio/miniaudio.c",
        "vendor/imgui/backends/imgui_impl_glfw.cpp",
        "vendor/imgui/backends/imgui_impl_opengl3.cpp"
    }

    defines
    {
        "_CRT_SECURE_NO_WARNINGS",
        "ASIO_STANDALONE",
        "ASIO_NO_DEPRECATED"
    }
    filter {"files:vendor/miniaudio/miniaudio.c"}
        defines {"MINIAUDIO_IMPLEMENTATION"}
    filter {}

    includedirs
    {
        "src",
        "%{IncludeDir.GLFW}",
        "%{IncludeDir.ImGui}",
        "%{IncludeDir.asio}",
        "%{IncludeDir.miniaudio}"
    }

    links
    {
        "GLFW",
        "ImGui"
    }

    filter "system:windows"
        systemversion "latest"
        
        links
        {
            "opengl32.lib",
            "ws2_32.lib",
            "winmm.lib"
        }

    filter "system:linux"
        pic "On"
        systemversion "latest"
        
        links
        {
            "GL",
            "pthread",
            "m",
            "dl"
        }

        buildoptions
        {
            "`pkg-config --cflags gtk+-3.0`"
        }

        linkoptions
        {
            "`pkg-config --libs gtk+-3.0`"
        }

    filter "system:macosx"
        links
        {
            "OpenGL.framework",
            "Cocoa.framework",
            "IOKit.framework",
            "CoreVideo.framework",
            "AudioUnit.framework",
            "AudioToolbox.framework"
        }

    filter "configurations:Debug"
        defines "AS_DEBUG"
        runtime "Debug"
        symbols "on"

    filter "configurations:Release"
        defines "AS_RELEASE"
        runtime "Release"
        optimize "on"