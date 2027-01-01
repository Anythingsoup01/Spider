Project = {
  name = "spider-server",
  -- These two have to be written exactly like this, capitals included
  kind = "StaticLib", -- ConsoleApp, StaticLib, SharedLib or Test
  language = "C++",    -- C++, C or ASM
  dialect = "23",      -- The C or C++ standard, depending on the language

  files = {
    "src/**.cpp"
  },

  includedirs = {
    "src/Server",
    "${WORKSPACEDIR}/Spider/src"
  },

  links = {
    "spider-core",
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
