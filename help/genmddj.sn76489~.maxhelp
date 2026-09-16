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
          "text": "genmddj.sn76489~",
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
          "text": "Genesis PSG \u00b7 three square waves + noise \u00b7 PAL by default",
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
          "id": "steps",
          "maxclass": "comment",
          "patching_rect": [
            25,
            110,
            940,
            28
          ],
          "text": "1  Choose a channel     2  Set frequency     3  Play / unmute     4  Enable audio below",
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
          "id": "channel",
          "maxclass": "message",
          "patching_rect": [
            25,
            157,
            137,
            26
          ],
          "text": "ch 1",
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
          "id": "freq",
          "maxclass": "message",
          "patching_rect": [
            178,
            157,
            137,
            26
          ],
          "text": "freq 440.",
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
          "id": "on",
          "maxclass": "message",
          "patching_rect": [
            331,
            157,
            137,
            26
          ],
          "text": "attenuation 4",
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
          "id": "off",
          "maxclass": "message",
          "patching_rect": [
            484,
            157,
            137,
            26
          ],
          "text": "attenuation 15",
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
          "id": "init",
          "maxclass": "message",
          "patching_rect": [
            637,
            157,
            137,
            26
          ],
          "text": "init",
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
          "id": "info",
          "maxclass": "message",
          "patching_rect": [
            790,
            157,
            137,
            26
          ],
          "text": "info",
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
            260,
            935,
            32
          ],
          "text": "genmddj.sn76489~",
          "numinlets": 2,
          "numoutlets": 5,
          "outlettype": [
            "signal",
            "signal",
            "signal",
            "signal",
            "signal"
          ]
        }
      },
      {
        "box": {
          "id": "pal",
          "maxclass": "message",
          "patching_rect": [
            25,
            206,
            175,
            26
          ],
          "text": "region pal",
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
          "id": "ntsc",
          "maxclass": "message",
          "patching_rect": [
            212,
            206,
            175,
            26
          ],
          "text": "region ntsc",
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
          "id": "control",
          "maxclass": "message",
          "patching_rect": [
            399,
            206,
            175,
            26
          ],
          "text": "noise type white",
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
          "id": "mode",
          "maxclass": "message",
          "patching_rect": [
            586,
            206,
            175,
            26
          ],
          "text": "noise clock tone3",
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
          "id": "direct",
          "maxclass": "message",
          "patching_rect": [
            773,
            206,
            175,
            26
          ],
          "text": "ch 2 freq 330.",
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
          "id": "label0",
          "maxclass": "comment",
          "patching_rect": [
            25.0,
            305,
            80,
            25
          ],
          "text": "Mono mix",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 13
        }
      },
      {
        "box": {
          "id": "meter0",
          "maxclass": "meter~",
          "patching_rect": [
            25.0,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label1",
          "maxclass": "comment",
          "patching_rect": [
            242.5,
            305,
            80,
            25
          ],
          "text": "Tone 1",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 13
        }
      },
      {
        "box": {
          "id": "meter1",
          "maxclass": "meter~",
          "patching_rect": [
            242.5,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label2",
          "maxclass": "comment",
          "patching_rect": [
            460.0,
            305,
            80,
            25
          ],
          "text": "Tone 2",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 13
        }
      },
      {
        "box": {
          "id": "meter2",
          "maxclass": "meter~",
          "patching_rect": [
            460.0,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label3",
          "maxclass": "comment",
          "patching_rect": [
            677.5,
            305,
            80,
            25
          ],
          "text": "Tone 3",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 13
        }
      },
      {
        "box": {
          "id": "meter3",
          "maxclass": "meter~",
          "patching_rect": [
            677.5,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label4",
          "maxclass": "comment",
          "patching_rect": [
            895.0,
            305,
            80,
            25
          ],
          "text": "Noise",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 13
        }
      },
      {
        "box": {
          "id": "meter4",
          "maxclass": "meter~",
          "patching_rect": [
            895.0,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "outnote",
          "maxclass": "comment",
          "patching_rect": [
            25,
            372,
            940,
            45
          ],
          "text": "Outputs: mono mix, tone 1, tone 2, tone 3, noise. The mix is the sum of the four voice outputs.",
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
          "id": "gainlabel",
          "maxclass": "comment",
          "patching_rect": [
            25,
            440,
            220,
            25
          ],
          "text": "Listening gain (starts at zero)",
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
            260,
            440,
            90,
            25
          ],
          "minimum": 0.0,
          "maximum": 1.0
        }
      },
      {
        "box": {
          "id": "mulL",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            482,
            110,
            24
          ],
          "text": "*~ 0."
        }
      },
      {
        "box": {
          "id": "mulR",
          "maxclass": "newobj",
          "patching_rect": [
            160,
            482,
            110,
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
            535,
            45,
            45
          ]
        }
      },
      {
        "box": {
          "id": "audiohint",
          "maxclass": "comment",
          "patching_rect": [
            100,
            530,
            830,
            50
          ],
          "text": "Set gain to 0.05, then click the speaker button. Attenuation: 0 = loudest, 15 = muted.",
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
          "id": "footer",
          "maxclass": "comment",
          "patching_rect": [
            25,
            615,
            930,
            75
          ],
          "text": "Float/int/signal units are identical. ch N selects shared inputs; ch N parameter value addresses a voice directly.\nOptional @signals creates fixed parameter inlets. See docs/PARAMETERS.md and the examples folder.",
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
            "channel",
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
            "freq",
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
            "on",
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
            "off",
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
            "init",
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
            "info",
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
            "pal",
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
            "ntsc",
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
            "control",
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
            "mode",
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
            "direct",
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
            "meter0",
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
            "meter1",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            2
          ],
          "destination": [
            "meter2",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            3
          ],
          "destination": [
            "meter3",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            4
          ],
          "destination": [
            "meter4",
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
            "mulL",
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
            "mulL",
            1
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
            "mulR",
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
            "mulR",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "mulL",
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
            "mulR",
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
