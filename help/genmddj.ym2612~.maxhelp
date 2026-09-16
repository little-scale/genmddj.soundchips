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
          "text": "genmddj.ym2612~",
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
          "text": "Six FM voices + 8-bit DAC \u00b7 PIANO1 \u00b7 PAL by default",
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
          "text": "trigger",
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
          "text": "gate 0",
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
          "text": "genmddj.ym2612~",
          "numinlets": 3,
          "numoutlets": 14,
          "outlettype": [
            "signal",
            "signal",
            "signal",
            "signal",
            "signal",
            "signal",
            "signal",
            "signal",
            "signal",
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
          "text": "op 2 tl 40",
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
          "text": "mixmodel ym2612",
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
            70,
            25
          ],
          "text": "Mix L",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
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
            91.92307692307692,
            305,
            70,
            25
          ],
          "text": "Mix R",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter1",
          "maxclass": "meter~",
          "patching_rect": [
            91.92307692307692,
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
            158.84615384615384,
            305,
            70,
            25
          ],
          "text": "Ch 1 L",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter2",
          "maxclass": "meter~",
          "patching_rect": [
            158.84615384615384,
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
            225.76923076923077,
            305,
            70,
            25
          ],
          "text": "Ch 1 R",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter3",
          "maxclass": "meter~",
          "patching_rect": [
            225.76923076923077,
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
            292.6923076923077,
            305,
            70,
            25
          ],
          "text": "Ch 2 L",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter4",
          "maxclass": "meter~",
          "patching_rect": [
            292.6923076923077,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label5",
          "maxclass": "comment",
          "patching_rect": [
            359.6153846153846,
            305,
            70,
            25
          ],
          "text": "Ch 2 R",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter5",
          "maxclass": "meter~",
          "patching_rect": [
            359.6153846153846,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label6",
          "maxclass": "comment",
          "patching_rect": [
            426.53846153846155,
            305,
            70,
            25
          ],
          "text": "Ch 3 L",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter6",
          "maxclass": "meter~",
          "patching_rect": [
            426.53846153846155,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label7",
          "maxclass": "comment",
          "patching_rect": [
            493.46153846153845,
            305,
            70,
            25
          ],
          "text": "Ch 3 R",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter7",
          "maxclass": "meter~",
          "patching_rect": [
            493.46153846153845,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label8",
          "maxclass": "comment",
          "patching_rect": [
            560.3846153846154,
            305,
            70,
            25
          ],
          "text": "Ch 4 L",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter8",
          "maxclass": "meter~",
          "patching_rect": [
            560.3846153846154,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label9",
          "maxclass": "comment",
          "patching_rect": [
            627.3076923076923,
            305,
            70,
            25
          ],
          "text": "Ch 4 R",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter9",
          "maxclass": "meter~",
          "patching_rect": [
            627.3076923076923,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label10",
          "maxclass": "comment",
          "patching_rect": [
            694.2307692307692,
            305,
            70,
            25
          ],
          "text": "Ch 5 L",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter10",
          "maxclass": "meter~",
          "patching_rect": [
            694.2307692307692,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label11",
          "maxclass": "comment",
          "patching_rect": [
            761.1538461538461,
            305,
            70,
            25
          ],
          "text": "Ch 5 R",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter11",
          "maxclass": "meter~",
          "patching_rect": [
            761.1538461538461,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label12",
          "maxclass": "comment",
          "patching_rect": [
            828.0769230769231,
            305,
            70,
            25
          ],
          "text": "Ch 6 L",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter12",
          "maxclass": "meter~",
          "patching_rect": [
            828.0769230769231,
            337,
            48,
            15
          ]
        }
      },
      {
        "box": {
          "id": "label13",
          "maxclass": "comment",
          "patching_rect": [
            895.0,
            305,
            70,
            25
          ],
          "text": "Ch 6 R",
          "textcolor": [
            0.85,
            0.88,
            0.93,
            1
          ],
          "fontsize": 10
        }
      },
      {
        "box": {
          "id": "meter13",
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
          "text": "Outputs: ladder-character stereo mix, then six clean stereo pairs. Channel 6 becomes DAC when enabled.",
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
          "text": "Set gain to 0.05, then click the speaker button. Pitch changes do not retrigger the envelope.",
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
            5
          ],
          "destination": [
            "meter5",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            6
          ],
          "destination": [
            "meter6",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            7
          ],
          "destination": [
            "meter7",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            8
          ],
          "destination": [
            "meter8",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            9
          ],
          "destination": [
            "meter9",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            10
          ],
          "destination": [
            "meter10",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            11
          ],
          "destination": [
            "meter11",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            12
          ],
          "destination": [
            "meter12",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "chip",
            13
          ],
          "destination": [
            "meter13",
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
            1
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
