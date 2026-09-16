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
      1100,
      730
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
          "text": "Global attributes",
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
          "text": "Native Max attributes \u00b7 edits work with DSP off \u00b7 each object stores its own settings",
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
          "id": "ymtitle",
          "maxclass": "comment",
          "patching_rect": [
            25,
            112,
            520,
            25
          ],
          "text": "YM2612",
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
          "id": "psgtitle",
          "maxclass": "comment",
          "patching_rect": [
            615,
            112,
            430,
            25
          ],
          "text": "Genesis PSG",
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
          "id": "ymattr0",
          "maxclass": "attrui",
          "patching_rect": [
            25,
            150,
            255,
            26
          ],
          "attr": "region"
        }
      },
      {
        "box": {
          "id": "ymattr1",
          "maxclass": "attrui",
          "patching_rect": [
            310,
            150,
            255,
            26
          ],
          "attr": "mixmodel"
        }
      },
      {
        "box": {
          "id": "ymattr2",
          "maxclass": "attrui",
          "patching_rect": [
            25,
            190,
            255,
            26
          ],
          "attr": "channel"
        }
      },
      {
        "box": {
          "id": "ymattr3",
          "maxclass": "attrui",
          "patching_rect": [
            310,
            190,
            255,
            26
          ],
          "attr": "ch3.mode"
        }
      },
      {
        "box": {
          "id": "ymattr4",
          "maxclass": "attrui",
          "patching_rect": [
            25,
            230,
            255,
            26
          ],
          "attr": "lfo.enable"
        }
      },
      {
        "box": {
          "id": "ymattr5",
          "maxclass": "attrui",
          "patching_rect": [
            310,
            230,
            255,
            26
          ],
          "attr": "lfo.rate"
        }
      },
      {
        "box": {
          "id": "ymattr6",
          "maxclass": "attrui",
          "patching_rect": [
            25,
            270,
            255,
            26
          ],
          "attr": "timerA.value"
        }
      },
      {
        "box": {
          "id": "ymattr7",
          "maxclass": "attrui",
          "patching_rect": [
            310,
            270,
            255,
            26
          ],
          "attr": "timerB.value"
        }
      },
      {
        "box": {
          "id": "ymattr8",
          "maxclass": "attrui",
          "patching_rect": [
            25,
            310,
            255,
            26
          ],
          "attr": "timerA.run"
        }
      },
      {
        "box": {
          "id": "ymattr9",
          "maxclass": "attrui",
          "patching_rect": [
            310,
            310,
            255,
            26
          ],
          "attr": "timerB.run"
        }
      },
      {
        "box": {
          "id": "ymattr10",
          "maxclass": "attrui",
          "patching_rect": [
            25,
            350,
            255,
            26
          ],
          "attr": "timerA.flag"
        }
      },
      {
        "box": {
          "id": "ymattr11",
          "maxclass": "attrui",
          "patching_rect": [
            310,
            350,
            255,
            26
          ],
          "attr": "timerB.flag"
        }
      },
      {
        "box": {
          "id": "ymattr12",
          "maxclass": "attrui",
          "patching_rect": [
            25,
            390,
            255,
            26
          ],
          "attr": "dac.enable"
        }
      },
      {
        "box": {
          "id": "ymattr13",
          "maxclass": "attrui",
          "patching_rect": [
            310,
            390,
            255,
            26
          ],
          "attr": "dac.byte"
        }
      },
      {
        "box": {
          "id": "psgattr0",
          "maxclass": "attrui",
          "patching_rect": [
            615,
            150,
            430,
            26
          ],
          "attr": "region"
        }
      },
      {
        "box": {
          "id": "psgattr1",
          "maxclass": "attrui",
          "patching_rect": [
            615,
            190,
            430,
            26
          ],
          "attr": "channel"
        }
      },
      {
        "box": {
          "id": "psgattr2",
          "maxclass": "attrui",
          "patching_rect": [
            615,
            230,
            430,
            26
          ],
          "attr": "noise.type"
        }
      },
      {
        "box": {
          "id": "psgattr3",
          "maxclass": "attrui",
          "patching_rect": [
            615,
            270,
            430,
            26
          ],
          "attr": "noise.clock"
        }
      },
      {
        "box": {
          "id": "ym",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            455,
            540,
            30
          ],
          "text": "genmddj.ym2612~"
        }
      },
      {
        "box": {
          "id": "psg",
          "maxclass": "newobj",
          "patching_rect": [
            615,
            455,
            430,
            30
          ],
          "text": "genmddj.sn76489~"
        }
      },
      {
        "box": {
          "id": "qym",
          "maxclass": "message",
          "patching_rect": [
            25,
            510,
            540,
            26
          ],
          "text": "getregion, getlfo.rate, getchannel, getch3.mode",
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
          "id": "qpsg",
          "maxclass": "message",
          "patching_rect": [
            615,
            510,
            430,
            26
          ],
          "text": "getregion, getnoise.type, getnoise.clock",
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
          "id": "note",
          "maxclass": "comment",
          "patching_rect": [
            25,
            575,
            1030,
            100
          ],
          "text": "Click query messages to print configured values in the Max Console.\nUse the object help patches for listening. This example has no speaker output.\nGlobal attributes are saved with the patch. A connected signal overrides its stored setting during playback.",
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
            "ymattr0",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr1",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr2",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr3",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr4",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr5",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr6",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr7",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr8",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr9",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr10",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr11",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr12",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ymattr13",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "psgattr0",
            0
          ],
          "destination": [
            "psg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "psgattr1",
            0
          ],
          "destination": [
            "psg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "psgattr2",
            0
          ],
          "destination": [
            "psg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "psgattr3",
            0
          ],
          "destination": [
            "psg",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "qym",
            0
          ],
          "destination": [
            "ym",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "qpsg",
            0
          ],
          "destination": [
            "psg",
            0
          ]
        }
      }
    ]
  }
}
