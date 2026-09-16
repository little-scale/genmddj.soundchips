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
      590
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
          "text": "Channel 6 as an 8-bit DAC",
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
          "text": "A normal bipolar Max signal feeds the YM DAC; channel 6 outputs carry the result.",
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
          "id": "src",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            135,
            150,
            24
          ],
          "text": "cycle~ 220."
        }
      },
      {
        "box": {
          "id": "enable",
          "maxclass": "message",
          "patching_rect": [
            300,
            130,
            180,
            26
          ],
          "text": "dac.enable 1",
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
          "id": "disable",
          "maxclass": "message",
          "patching_rect": [
            530,
            130,
            180,
            26
          ],
          "text": "dac.enable 0",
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
            240,
            920,
            32
          ],
          "text": "genmddj.ym2612~"
        }
      },
      {
        "box": {
          "id": "l",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            340,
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
            250,
            340,
            150,
            24
          ],
          "text": "*~ 0."
        }
      },
      {
        "box": {
          "id": "gain",
          "maxclass": "flonum",
          "patching_rect": [
            500,
            340,
            90,
            25
          ],
          "minimum": 0.0,
          "maximum": 1.0
        }
      },
      {
        "box": {
          "id": "dac",
          "maxclass": "ezdac~",
          "patching_rect": [
            25,
            435,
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
            428,
            820,
            75
          ],
          "text": "Click dac.enable 1, set gain to 0.05, then enable audio.\nInput \u22121\u2026+1 becomes DAC bytes 0\u2026255. DAC zero is byte 128. Outputs 13/14 are channel 6 L/R.",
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
            "src",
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
            "enable",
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
            "disable",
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
