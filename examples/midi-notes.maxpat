{
  "patcher": {
    "fileversion": 1,
    "appversion": {
      "major": 9,
      "minor": 0,
      "revision": 0,
      "architecture": "x64",
      "modernui": 1
    },
    "rect": [
      70,
      90,
      1050,
      850
    ],
    "default_fontsize": 13,
    "default_fontname": "Arial",
    "bgcolor": [
      0.11,
      0.12,
      0.15,
      1
    ],
    "boxes": [
      {
        "box": {
          "id": "title",
          "maxclass": "comment",
          "patching_rect": [
            25,
            18,
            950,
            42
          ],
          "text": "MIDI notes and carrier velocity",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 27,
          "fontface": 1
        }
      },
      {
        "box": {
          "id": "subtitle",
          "maxclass": "comment",
          "patching_rect": [
            25,
            65,
            940,
            38
          ],
          "text": "midinote channel pitch velocity \u00b7 six FM voices \u00b7 PIANO1 \u00b7 PAL",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 14
        }
      },
      {
        "box": {
          "id": "notein",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            130,
            150,
            24
          ],
          "text": "notein"
        }
      },
      {
        "box": {
          "id": "poly",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            205,
            340,
            24
          ],
          "text": "poly 6 1"
        }
      },
      {
        "box": {
          "id": "pack",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            265,
            340,
            24
          ],
          "text": "pack i i i"
        }
      },
      {
        "box": {
          "id": "prepend",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            320,
            340,
            24
          ],
          "text": "prepend midinote"
        }
      },
      {
        "box": {
          "id": "flow",
          "maxclass": "comment",
          "patching_rect": [
            430,
            125,
            575,
            120
          ],
          "text": "MIDI input \u2192 six allocated chip voices.\nThe first number is the chip voice (1\u20136).\nPitch remains a MIDI note number.\nVelocity 0 releases the matching note.",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ]
        }
      },
      {
        "box": {
          "id": "velocity127",
          "maxclass": "message",
          "patching_rect": [
            430,
            270,
            260,
            26
          ],
          "text": "midinote 1 60 127",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "velocity64",
          "maxclass": "message",
          "patching_rect": [
            715,
            270,
            260,
            26
          ],
          "text": "midinote 1 60 64",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "velocity32",
          "maxclass": "message",
          "patching_rect": [
            430,
            320,
            260,
            26
          ],
          "text": "midinote 1 60 32",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "velocity0",
          "maxclass": "message",
          "patching_rect": [
            715,
            320,
            260,
            26
          ],
          "text": "midinote 1 60 0",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "chip",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            400,
            975,
            32
          ],
          "text": "genmddj.ym2612~"
        }
      },
      {
        "box": {
          "id": "alloff",
          "maxclass": "message",
          "patching_rect": [
            745,
            360,
            255,
            26
          ],
          "text": "allnotesoff",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "gainlabel",
          "maxclass": "comment",
          "patching_rect": [
            25,
            470,
            260,
            25
          ],
          "text": "Listening gain (try 0.05)",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ]
        }
      },
      {
        "box": {
          "id": "gain",
          "maxclass": "flonum",
          "patching_rect": [
            315,
            470,
            90,
            25
          ],
          "minimum": 0.0,
          "maximum": 1.0
        }
      },
      {
        "box": {
          "id": "l",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            520,
            150,
            24
          ],
          "text": "*~ 0."
        }
      },
      {
        "box": {
          "id": "r",
          "maxclass": "newobj",
          "patching_rect": [
            245,
            520,
            150,
            24
          ],
          "text": "*~ 0."
        }
      },
      {
        "box": {
          "id": "dac",
          "maxclass": "ezdac~",
          "patching_rect": [
            25,
            580,
            45,
            45
          ]
        }
      },
      {
        "box": {
          "id": "listen",
          "maxclass": "comment",
          "patching_rect": [
            110,
            575,
            890,
            90
          ],
          "text": "Set gain, then enable audio. Play your MIDI keyboard or click the velocity examples.\nLower velocities attenuate carriers; the saved patch TL values stay unchanged.\nThe zero-velocity message releases channel 1, note 60.",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ]
        }
      },
      {
        "box": {
          "id": "sharedlabel",
          "maxclass": "comment",
          "patching_rect": [
            25,
            690,
            975,
            30
          ],
          "text": "Shared patch edits \u2014 all six voices keep their individual notes and velocities",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontface": 1
        }
      },
      {
        "box": {
          "id": "shared0",
          "maxclass": "message",
          "patching_rect": [
            25,
            735,
            300,
            28
          ],
          "text": "ch 0 algorithm 2",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "shared1",
          "maxclass": "message",
          "patching_rect": [
            350,
            735,
            300,
            28
          ],
          "text": "ch 0 op 1 tl 40",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "shared2",
          "maxclass": "message",
          "patching_rect": [
            675,
            735,
            300,
            28
          ],
          "text": "ch 0 op 4 release 8",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "sharedhint",
          "maxclass": "comment",
          "patching_rect": [
            25,
            785,
            975,
            28
          ],
          "text": "ch 0 applies to this message only. The selected channel stays unchanged.",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ]
        }
      },
      {
        "box": {
          "id": "banklabel",
          "maxclass": "comment",
          "patching_rect": [
            580,
            470,
            420,
            25
          ],
          "text": "Choose an instrument for all voices",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ]
        }
      },
      {
        "box": {
          "id": "piano",
          "maxclass": "message",
          "patching_rect": [
            580,
            510,
            195,
            26
          ],
          "text": "preset 0 0",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      },
      {
        "box": {
          "id": "brass",
          "maxclass": "message",
          "patching_rect": [
            800,
            510,
            195,
            26
          ],
          "text": "preset 0 6",
          "bgcolor": [
            0.22,
            0.27,
            0.31,
            1
          ],
          "textcolor": [
            0.91,
            0.98,
            0.87,
            1
          ]
        }
      }
    ],
    "lines": [
      {
        "patchline": {
          "source": [
            "notein",
            0
          ],
          "destination": [
            "poly",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "notein",
            1
          ],
          "destination": [
            "poly",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "poly",
            0
          ],
          "destination": [
            "pack",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "poly",
            1
          ],
          "destination": [
            "pack",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "poly",
            2
          ],
          "destination": [
            "pack",
            2
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "pack",
            0
          ],
          "destination": [
            "prepend",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "velocity127",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "velocity64",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "velocity32",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "velocity0",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "prepend",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "alloff",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            0
          ],
          "destination": [
            "l",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            1
          ],
          "destination": [
            "r",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "gain",
            0
          ],
          "destination": [
            "l",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "gain",
            0
          ],
          "destination": [
            "r",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "l",
            0
          ],
          "destination": [
            "dac",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "r",
            0
          ],
          "destination": [
            "dac",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "shared0",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "shared1",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "shared2",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "piano",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "brass",
            0
          ],
          "destination": [
            "chip",
            0
          ]
        }
      }
    ]
  }
}
