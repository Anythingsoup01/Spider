Project = {
  name = "spider-core",
  kind = "StaticLib",
  language = "C++",
  dialect = "23",

  pch = "src/spch.h",

  files = {
    "src/**.cpp",
  },

  includedirs = {
    "src",
  },

  flags = {
    "-Wall",
    "-Werror",
  },

  filters = {
    {
      type = "configuration",
      param = "Debug",
      flags = {
        "-O0",
        "-g"
      },
    },
    {
      type = "configuration",
      param = "Release",
      flags = {
        "-O2",
      },
    },
  }
}
