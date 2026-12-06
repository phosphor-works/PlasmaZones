// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/// The decoration resolution of every path of the old fixed surface table of
/// phosphor-surface (DecorationSupportedPaths.h), before each host registered
/// its own surfaces. Generated once with that code: "tree" is the stored tree
/// (with an override at the unknown path window.bogus), "kept" is what its
/// parse kept, and "resolved" is resolve() of each supported path. The tests
/// that read it check that the registered tables resolve each path the same.
inline constexpr char kDecorationResolutionGolden[] = R"json(
{
  "kept": [
    "window",
    "window.snapped",
    "window.floating",
    "osd",
    "popup",
    "popup.cheatsheet",
    "shell",
    "shell.panel",
    "shell.phosphor",
    "shell.phosphor.osd",
    "pointer"
  ],
  "resolved": {
    "osd": {
      "chain": [
        "base"
      ],
      "disabledPacks": [
        "base"
      ],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    },
    "pointer": {
      "chain": [
        "halo"
      ],
      "disabledPacks": [],
      "parameters": {},
      "presetIds": {}
    },
    "popup": {
      "chain": [
        "p"
      ],
      "disabledPacks": [],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    },
    "popup.cheatsheet": {
      "chain": [
        "pc"
      ],
      "disabledPacks": [],
      "parameters": {
        "pc": {
          "k": 3
        }
      },
      "presetIds": {}
    },
    "popup.layoutPicker": {
      "chain": [
        "p"
      ],
      "disabledPacks": [],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    },
    "popup.snapAssist": {
      "chain": [
        "p"
      ],
      "disabledPacks": [],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    },
    "popup.zoneSelector": {
      "chain": [
        "p"
      ],
      "disabledPacks": [],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    },
    "shell": {
      "chain": [],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.appletPopup": {
      "chain": [],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.panel": {
      "chain": [
        "sp"
      ],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.phosphor": {
      "chain": [
        "sph"
      ],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.phosphor.bar": {
      "chain": [
        "sph"
      ],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.phosphor.lock": {
      "chain": [
        "sph"
      ],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.phosphor.notification": {
      "chain": [
        "sph"
      ],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.phosphor.osd": {
      "chain": [
        "spo"
      ],
      "disabledPacks": [
        "sph"
      ],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.phosphor.picker": {
      "chain": [
        "sph"
      ],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "shell.phosphor.popout": {
      "chain": [
        "sph"
      ],
      "disabledPacks": [],
      "parameters": {
        "s": {
          "k": 2
        }
      },
      "presetIds": {}
    },
    "window": {
      "chain": [
        "w"
      ],
      "disabledPacks": [],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    },
    "window.floating": {
      "chain": [],
      "disabledPacks": [],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    },
    "window.snapped": {
      "chain": [
        "w"
      ],
      "disabledPacks": [],
      "parameters": {
        "w": {
          "k": 1
        }
      },
      "presetIds": {}
    },
    "window.tiled": {
      "chain": [
        "w"
      ],
      "disabledPacks": [],
      "parameters": {
        "base": {
          "k": 0
        }
      },
      "presetIds": {}
    }
  },
  "tree": {
    "baseline": {
      "chain": [
        "base"
      ],
      "parameters": {
        "base": {
          "k": 0
        }
      }
    },
    "overrides": [
      {
        "path": "window",
        "profile": {
          "chain": [
            "w"
          ]
        }
      },
      {
        "path": "window.snapped",
        "profile": {
          "parameters": {
            "w": {
              "k": 1
            }
          }
        }
      },
      {
        "path": "window.floating",
        "profile": {
          "chain": []
        }
      },
      {
        "path": "window.bogus",
        "profile": {
          "chain": [
            "junk"
          ]
        }
      },
      {
        "path": "osd",
        "profile": {
          "disabledPacks": [
            "base"
          ]
        }
      },
      {
        "path": "popup",
        "profile": {
          "chain": [
            "p"
          ]
        }
      },
      {
        "path": "popup.cheatsheet",
        "profile": {
          "chain": [
            "pc"
          ],
          "parameters": {
            "pc": {
              "k": 3
            }
          }
        }
      },
      {
        "path": "shell",
        "profile": {
          "parameters": {
            "s": {
              "k": 2
            }
          }
        }
      },
      {
        "path": "shell.panel",
        "profile": {
          "chain": [
            "sp"
          ]
        }
      },
      {
        "path": "shell.phosphor",
        "profile": {
          "chain": [
            "sph"
          ]
        }
      },
      {
        "path": "shell.phosphor.osd",
        "profile": {
          "chain": [
            "spo"
          ],
          "disabledPacks": [
            "sph"
          ]
        }
      },
      {
        "path": "pointer",
        "profile": {
          "chain": [
            "halo"
          ]
        }
      }
    ]
  }
}
)json";
