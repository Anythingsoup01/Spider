Project = {
  name = "webtest",
  kind = "Test",
  language = "C++",
  dialect = "23",

  files = {
    "main.cpp",
  },

  includedirs = {
    "${WORKSPACEDIR}/Server/src",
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
  },

  links = {
    "spider-server"
  }
}
