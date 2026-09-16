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
      1000,
      650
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
          "text": "Independent channel modulation",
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
          "text": "Fixed @signals bindings bypass selected-channel routing. Audio starts muted.",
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
          "id": "vib",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            120,
            150,
            24
          ],
          "text": "cycle~ 5"
        }
      },
      {
        "box": {
          "id": "depth",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            165,
            150,
            24
          ],
          "text": "*~ 6."
        }
      },
      {
        "box": {
          "id": "base",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            205,
            150,
            24
          ],
          "text": "+~ 440."
        }
      },
      {
        "box": {
          "id": "freq2",
          "maxclass": "newobj",
          "patching_rect": [
            220,
            205,
            150,
            24
          ],
          "text": "sig~ 330."
        }
      },
      {
        "box": {
          "id": "gate",
          "maxclass": "toggle",
          "patching_rect": [
            420,
            120,
            24,
            24
          ]
        }
      },
      {
        "box": {
          "id": "gatesig",
          "maxclass": "newobj",
          "patching_rect": [
            420,
            205,
            150,
            24
          ],
          "text": "sig~"
        }
      },
      {
        "box": {
          "id": "chip",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            270,
            920,
            32
          ],
          "text": "genmddj.ym2612~ @signals ch1.freq ch2.freq ch1.gate"
        }
      },
      {
        "box": {
          "id": "play2",
          "maxclass": "message",
          "patching_rect": [
            660,
            120,
            160,
            25
          ],
          "text": "ch 2 gate 1",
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
          "id": "stop2",
          "maxclass": "message",
          "patching_rect": [
            660,
            165,
            160,
            25
          ],
          "text": "ch 2 gate 0",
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
          "id": "gain",
          "maxclass": "flonum",
          "patching_rect": [
            200,
            355,
            80,
            25
          ],
          "minimum": 0.0,
          "maximum": 1.0
        }
      },
      {
        "box": {
          "id": "gainlabel",
          "maxclass": "comment",
          "patching_rect": [
            25,
            355,
            160,
            25
          ],
          "text": "Gain (try 0.05)",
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
          "id": "l",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            410,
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
            240,
            410,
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
            485,
            45,
            45
          ]
        }
      },
      {
        "box": {
          "id": "note",
          "maxclass": "comment",
          "patching_rect": [
            110,
            485,
            820,
            65
          ],
          "text": "The 440 Hz request is quantized to the nearest PAL YM frequency. No implicit smoothing.\nEach channel keeps its own PIANO1 patch; both can play at once.",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ]
        }
      }
    ],
    "lines": [
      {
        "patchline": {
          "source": [
            "vib",
            0
          ],
          "destination": [
            "depth",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "depth",
            0
          ],
          "destination": [
            "base",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "gate",
            0
          ],
          "destination": [
            "gatesig",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "base",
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
            "freq2",
            0
          ],
          "destination": [
            "chip",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "gatesig",
            0
          ],
          "destination": [
            "chip",
            2
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "play2",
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
            "stop2",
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
      }
    ]
  }
}
