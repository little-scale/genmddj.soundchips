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
      1240,
      1510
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
          "text": "genmddj.gmi \u00b7 instrument controls",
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
          "text": "Read a GMI file into four-operator controls. Pan is omitted. No speaker output in this patch.",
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
          "id": "read",
          "maxclass": "message",
          "patching_rect": [
            25,
            115,
            70,
            27
          ],
          "text": "read",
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
          "id": "bang",
          "maxclass": "message",
          "patching_rect": [
            105,
            115,
            70,
            27
          ],
          "text": "bang",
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
          "id": "preset0",
          "maxclass": "message",
          "patching_rect": [
            185,
            115,
            110,
            27
          ],
          "text": "preset 0",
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
          "id": "preset6",
          "maxclass": "message",
          "patching_rect": [
            300,
            115,
            110,
            27
          ],
          "text": "preset 6",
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
          "id": "presetlist",
          "maxclass": "message",
          "patching_rect": [
            415,
            115,
            110,
            27
          ],
          "text": "presetlist",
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
          "id": "reloadbank",
          "maxclass": "message",
          "patching_rect": [
            25,
            200,
            150,
            25
          ],
          "text": "reloadbank",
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
          "id": "reader",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            163,
            500,
            28
          ],
          "text": "genmddj.gmi",
          "numinlets": 1,
          "numoutlets": 2,
          "outlettype": [
            "",
            ""
          ]
        }
      },
      {
        "box": {
          "id": "instructions",
          "maxclass": "comment",
          "patching_rect": [
            550,
            110,
            655,
            62
          ],
          "text": "1 Click preset 0 (PIANO1) or preset 6 (BRASS1).  2 Inspect the sliders.\n3 Click APPLY to send all displayed controls. Later slider edits go directly to the YM.",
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
          "id": "metadata",
          "maxclass": "newobj",
          "patching_rect": [
            700,
            200,
            210,
            24
          ],
          "text": "print genmddj.gmi"
        }
      },
      {
        "box": {
          "id": "route",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            242,
            1180,
            28
          ],
          "text": "route multiple detune tl ratescale attack decay sustainrate sustainlevel release amenable algorithm feedback ams fms ssg.enable ssg.hold ssg.alternate ssg.invert"
        }
      },
      {
        "box": {
          "id": "apply",
          "maxclass": "button",
          "patching_rect": [
            950,
            165,
            26,
            26
          ]
        }
      },
      {
        "box": {
          "id": "applylabel",
          "maxclass": "comment",
          "patching_rect": [
            985,
            165,
            230,
            28
          ],
          "text": "APPLY to all 6 channels",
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
          "id": "statusroute",
          "maxclass": "newobj",
          "patching_rect": [
            550,
            163,
            130,
            24
          ],
          "text": "route status"
        }
      },
      {
        "box": {
          "id": "loaded",
          "maxclass": "newobj",
          "patching_rect": [
            550,
            200,
            145,
            24
          ],
          "text": "sel loaded repeated"
        }
      },
      {
        "box": {
          "id": "ready",
          "maxclass": "message",
          "patching_rect": [
            925,
            200,
            35,
            24
          ],
          "text": "1",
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
          "id": "applygate",
          "maxclass": "newobj",
          "patching_rect": [
            1000,
            200,
            100,
            24
          ],
          "text": "gate 1"
        }
      },
      {
        "box": {
          "id": "label0",
          "maxclass": "comment",
          "patching_rect": [
            25,
            300,
            282,
            23
          ],
          "text": "multiple  \u00b7  0\u201315  \u00b7  OP1\u20134",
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
          "id": "set0",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            330,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui0",
          "maxclass": "multislider",
          "patching_rect": [
            25,
            363,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            15
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg0",
          "maxclass": "message",
          "patching_rect": [
            25,
            446,
            275,
            58
          ],
          "text": "ch 0 op 1 multiple $1, ch 0 op 2 multiple $2, ch 0 op 3 multiple $3, ch 0 op 4 multiple $4",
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
          "id": "label1",
          "maxclass": "comment",
          "patching_rect": [
            325,
            300,
            282,
            23
          ],
          "text": "detune  \u00b7  0\u20137  \u00b7  OP1\u20134",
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
          "id": "set1",
          "maxclass": "newobj",
          "patching_rect": [
            325,
            330,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui1",
          "maxclass": "multislider",
          "patching_rect": [
            325,
            363,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            7
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg1",
          "maxclass": "message",
          "patching_rect": [
            325,
            446,
            275,
            58
          ],
          "text": "ch 0 op 1 detune $1, ch 0 op 2 detune $2, ch 0 op 3 detune $3, ch 0 op 4 detune $4",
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
          "id": "label2",
          "maxclass": "comment",
          "patching_rect": [
            625,
            300,
            282,
            23
          ],
          "text": "tl  \u00b7  0\u2013127  \u00b7  OP1\u20134",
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
          "id": "set2",
          "maxclass": "newobj",
          "patching_rect": [
            625,
            330,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui2",
          "maxclass": "multislider",
          "patching_rect": [
            625,
            363,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            127
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg2",
          "maxclass": "message",
          "patching_rect": [
            625,
            446,
            275,
            58
          ],
          "text": "ch 0 op 1 tl $1, ch 0 op 2 tl $2, ch 0 op 3 tl $3, ch 0 op 4 tl $4",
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
          "id": "label3",
          "maxclass": "comment",
          "patching_rect": [
            925,
            300,
            282,
            23
          ],
          "text": "ratescale  \u00b7  0\u20133  \u00b7  OP1\u20134",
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
          "id": "set3",
          "maxclass": "newobj",
          "patching_rect": [
            925,
            330,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui3",
          "maxclass": "multislider",
          "patching_rect": [
            925,
            363,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            3
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg3",
          "maxclass": "message",
          "patching_rect": [
            925,
            446,
            275,
            58
          ],
          "text": "ch 0 op 1 ratescale $1, ch 0 op 2 ratescale $2, ch 0 op 3 ratescale $3, ch 0 op 4 ratescale $4",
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
          "id": "label4",
          "maxclass": "comment",
          "patching_rect": [
            25,
            517,
            282,
            23
          ],
          "text": "attack  \u00b7  0\u201331  \u00b7  OP1\u20134",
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
          "id": "set4",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            547,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui4",
          "maxclass": "multislider",
          "patching_rect": [
            25,
            580,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            31
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg4",
          "maxclass": "message",
          "patching_rect": [
            25,
            663,
            275,
            58
          ],
          "text": "ch 0 op 1 attack $1, ch 0 op 2 attack $2, ch 0 op 3 attack $3, ch 0 op 4 attack $4",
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
          "id": "label5",
          "maxclass": "comment",
          "patching_rect": [
            325,
            517,
            282,
            23
          ],
          "text": "decay  \u00b7  0\u201331  \u00b7  OP1\u20134",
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
          "id": "set5",
          "maxclass": "newobj",
          "patching_rect": [
            325,
            547,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui5",
          "maxclass": "multislider",
          "patching_rect": [
            325,
            580,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            31
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg5",
          "maxclass": "message",
          "patching_rect": [
            325,
            663,
            275,
            58
          ],
          "text": "ch 0 op 1 decay $1, ch 0 op 2 decay $2, ch 0 op 3 decay $3, ch 0 op 4 decay $4",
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
          "id": "label6",
          "maxclass": "comment",
          "patching_rect": [
            625,
            517,
            282,
            23
          ],
          "text": "sustainrate  \u00b7  0\u201331  \u00b7  OP1\u20134",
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
          "id": "set6",
          "maxclass": "newobj",
          "patching_rect": [
            625,
            547,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui6",
          "maxclass": "multislider",
          "patching_rect": [
            625,
            580,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            31
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg6",
          "maxclass": "message",
          "patching_rect": [
            625,
            663,
            275,
            58
          ],
          "text": "ch 0 op 1 sustainrate $1, ch 0 op 2 sustainrate $2, ch 0 op 3 sustainrate $3, ch 0 op 4 sustainrate $4",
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
          "id": "label7",
          "maxclass": "comment",
          "patching_rect": [
            925,
            517,
            282,
            23
          ],
          "text": "sustainlevel  \u00b7  0\u201315  \u00b7  OP1\u20134",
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
          "id": "set7",
          "maxclass": "newobj",
          "patching_rect": [
            925,
            547,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui7",
          "maxclass": "multislider",
          "patching_rect": [
            925,
            580,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            15
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg7",
          "maxclass": "message",
          "patching_rect": [
            925,
            663,
            275,
            58
          ],
          "text": "ch 0 op 1 sustainlevel $1, ch 0 op 2 sustainlevel $2, ch 0 op 3 sustainlevel $3, ch 0 op 4 sustainlevel $4",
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
          "id": "label8",
          "maxclass": "comment",
          "patching_rect": [
            25,
            734,
            282,
            23
          ],
          "text": "release  \u00b7  0\u201315  \u00b7  OP1\u20134",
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
          "id": "set8",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            764,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui8",
          "maxclass": "multislider",
          "patching_rect": [
            25,
            797,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            15
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg8",
          "maxclass": "message",
          "patching_rect": [
            25,
            880,
            275,
            58
          ],
          "text": "ch 0 op 1 release $1, ch 0 op 2 release $2, ch 0 op 3 release $3, ch 0 op 4 release $4",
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
          "id": "label9",
          "maxclass": "comment",
          "patching_rect": [
            325,
            734,
            282,
            23
          ],
          "text": "amenable  \u00b7  0\u20131  \u00b7  OP1\u20134",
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
          "id": "set9",
          "maxclass": "newobj",
          "patching_rect": [
            325,
            764,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui9",
          "maxclass": "multislider",
          "patching_rect": [
            325,
            797,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            1
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg9",
          "maxclass": "message",
          "patching_rect": [
            325,
            880,
            275,
            58
          ],
          "text": "ch 0 op 1 amenable $1, ch 0 op 2 amenable $2, ch 0 op 3 amenable $3, ch 0 op 4 amenable $4",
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
          "id": "label10",
          "maxclass": "comment",
          "patching_rect": [
            625,
            734,
            282,
            23
          ],
          "text": "algorithm  \u00b7  0\u20137",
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
          "id": "set10",
          "maxclass": "newobj",
          "patching_rect": [
            625,
            764,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui10",
          "maxclass": "multislider",
          "patching_rect": [
            625,
            797,
            275,
            70
          ],
          "size": 1,
          "setminmax": [
            0,
            7
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg10",
          "maxclass": "message",
          "patching_rect": [
            625,
            880,
            275,
            58
          ],
          "text": "ch 0 algorithm $1",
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
          "id": "label11",
          "maxclass": "comment",
          "patching_rect": [
            925,
            734,
            282,
            23
          ],
          "text": "feedback  \u00b7  0\u20137",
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
          "id": "set11",
          "maxclass": "newobj",
          "patching_rect": [
            925,
            764,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui11",
          "maxclass": "multislider",
          "patching_rect": [
            925,
            797,
            275,
            70
          ],
          "size": 1,
          "setminmax": [
            0,
            7
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg11",
          "maxclass": "message",
          "patching_rect": [
            925,
            880,
            275,
            58
          ],
          "text": "ch 0 feedback $1",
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
          "id": "label12",
          "maxclass": "comment",
          "patching_rect": [
            25,
            951,
            282,
            23
          ],
          "text": "ams  \u00b7  0\u20133",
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
          "id": "set12",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            981,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui12",
          "maxclass": "multislider",
          "patching_rect": [
            25,
            1014,
            275,
            70
          ],
          "size": 1,
          "setminmax": [
            0,
            3
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg12",
          "maxclass": "message",
          "patching_rect": [
            25,
            1097,
            275,
            58
          ],
          "text": "ch 0 ams $1",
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
          "id": "label13",
          "maxclass": "comment",
          "patching_rect": [
            325,
            951,
            282,
            23
          ],
          "text": "fms  \u00b7  0\u20137",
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
          "id": "set13",
          "maxclass": "newobj",
          "patching_rect": [
            325,
            981,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui13",
          "maxclass": "multislider",
          "patching_rect": [
            325,
            1014,
            275,
            70
          ],
          "size": 1,
          "setminmax": [
            0,
            7
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg13",
          "maxclass": "message",
          "patching_rect": [
            325,
            1097,
            275,
            58
          ],
          "text": "ch 0 fms $1",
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
          "id": "label14",
          "maxclass": "comment",
          "patching_rect": [
            625,
            951,
            282,
            23
          ],
          "text": "ssg.enable  \u00b7  0\u20131  \u00b7  OP1\u20134",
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
          "id": "set14",
          "maxclass": "newobj",
          "patching_rect": [
            625,
            981,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui14",
          "maxclass": "multislider",
          "patching_rect": [
            625,
            1014,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            1
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg14",
          "maxclass": "message",
          "patching_rect": [
            625,
            1097,
            275,
            58
          ],
          "text": "ch 0 op 1 ssg.enable $1, ch 0 op 2 ssg.enable $2, ch 0 op 3 ssg.enable $3, ch 0 op 4 ssg.enable $4",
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
          "id": "label15",
          "maxclass": "comment",
          "patching_rect": [
            925,
            951,
            282,
            23
          ],
          "text": "ssg.hold  \u00b7  0\u20131  \u00b7  OP1\u20134",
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
          "id": "set15",
          "maxclass": "newobj",
          "patching_rect": [
            925,
            981,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui15",
          "maxclass": "multislider",
          "patching_rect": [
            925,
            1014,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            1
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg15",
          "maxclass": "message",
          "patching_rect": [
            925,
            1097,
            275,
            58
          ],
          "text": "ch 0 op 1 ssg.hold $1, ch 0 op 2 ssg.hold $2, ch 0 op 3 ssg.hold $3, ch 0 op 4 ssg.hold $4",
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
          "id": "label16",
          "maxclass": "comment",
          "patching_rect": [
            25,
            1168,
            282,
            23
          ],
          "text": "ssg.alternate  \u00b7  0\u20131  \u00b7  OP1\u20134",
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
          "id": "set16",
          "maxclass": "newobj",
          "patching_rect": [
            25,
            1198,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui16",
          "maxclass": "multislider",
          "patching_rect": [
            25,
            1231,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            1
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg16",
          "maxclass": "message",
          "patching_rect": [
            25,
            1314,
            275,
            58
          ],
          "text": "ch 0 op 1 ssg.alternate $1, ch 0 op 2 ssg.alternate $2, ch 0 op 3 ssg.alternate $3, ch 0 op 4 ssg.alternate $4",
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
          "id": "label17",
          "maxclass": "comment",
          "patching_rect": [
            325,
            1168,
            282,
            23
          ],
          "text": "ssg.invert  \u00b7  0\u20131  \u00b7  OP1\u20134",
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
          "id": "set17",
          "maxclass": "newobj",
          "patching_rect": [
            325,
            1198,
            180,
            23
          ],
          "text": "prepend setlist"
        }
      },
      {
        "box": {
          "id": "ui17",
          "maxclass": "multislider",
          "patching_rect": [
            325,
            1231,
            275,
            70
          ],
          "size": 4,
          "setminmax": [
            0,
            1
          ],
          "settype": 0,
          "setstyle": 1,
          "contdata": 1
        }
      },
      {
        "box": {
          "id": "msg17",
          "maxclass": "message",
          "patching_rect": [
            325,
            1314,
            275,
            58
          ],
          "text": "ch 0 op 1 ssg.invert $1, ch 0 op 2 ssg.invert $2, ch 0 op 3 ssg.invert $3, ch 0 op 4 ssg.invert $4",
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
            1400,
            1180,
            30
          ],
          "text": "genmddj.ym2612~"
        }
      },
      {
        "box": {
          "id": "footer",
          "maxclass": "comment",
          "patching_rect": [
            25,
            1450,
            1180,
            55
          ],
          "text": "Preset/read/bang updates displays silently. APPLY and slider edits send native integer controls.\nGMI files beside the external autoload in natural filename order from slot 0. Reloadbank rescans. SSG flags load as zero.",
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
            "preset0",
            0
          ],
          "destination": [
            "reader",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "preset6",
            0
          ],
          "destination": [
            "reader",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "presetlist",
            0
          ],
          "destination": [
            "reader",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "reloadbank",
            0
          ],
          "destination": [
            "reader",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "read",
            0
          ],
          "destination": [
            "reader",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "bang",
            0
          ],
          "destination": [
            "reader",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "reader",
            1
          ],
          "destination": [
            "metadata",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "reader",
            0
          ],
          "destination": [
            "route",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "reader",
            1
          ],
          "destination": [
            "statusroute",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "statusroute",
            0
          ],
          "destination": [
            "loaded",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "loaded",
            0
          ],
          "destination": [
            "ready",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "loaded",
            1
          ],
          "destination": [
            "ready",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ready",
            0
          ],
          "destination": [
            "applygate",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "apply",
            0
          ],
          "destination": [
            "applygate",
            1
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "route",
            0
          ],
          "destination": [
            "set0",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set0",
            0
          ],
          "destination": [
            "ui0",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui0",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui0",
            0
          ],
          "destination": [
            "msg0",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg0",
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
            "route",
            1
          ],
          "destination": [
            "set1",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set1",
            0
          ],
          "destination": [
            "ui1",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui1",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui1",
            0
          ],
          "destination": [
            "msg1",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg1",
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
            "route",
            2
          ],
          "destination": [
            "set2",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set2",
            0
          ],
          "destination": [
            "ui2",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui2",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui2",
            0
          ],
          "destination": [
            "msg2",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg2",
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
            "route",
            3
          ],
          "destination": [
            "set3",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set3",
            0
          ],
          "destination": [
            "ui3",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui3",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui3",
            0
          ],
          "destination": [
            "msg3",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg3",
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
            "route",
            4
          ],
          "destination": [
            "set4",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set4",
            0
          ],
          "destination": [
            "ui4",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui4",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui4",
            0
          ],
          "destination": [
            "msg4",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg4",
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
            "route",
            5
          ],
          "destination": [
            "set5",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set5",
            0
          ],
          "destination": [
            "ui5",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui5",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui5",
            0
          ],
          "destination": [
            "msg5",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg5",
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
            "route",
            6
          ],
          "destination": [
            "set6",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set6",
            0
          ],
          "destination": [
            "ui6",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui6",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui6",
            0
          ],
          "destination": [
            "msg6",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg6",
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
            "route",
            7
          ],
          "destination": [
            "set7",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set7",
            0
          ],
          "destination": [
            "ui7",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui7",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui7",
            0
          ],
          "destination": [
            "msg7",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg7",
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
            "route",
            8
          ],
          "destination": [
            "set8",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set8",
            0
          ],
          "destination": [
            "ui8",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui8",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui8",
            0
          ],
          "destination": [
            "msg8",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg8",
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
            "route",
            9
          ],
          "destination": [
            "set9",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set9",
            0
          ],
          "destination": [
            "ui9",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui9",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui9",
            0
          ],
          "destination": [
            "msg9",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg9",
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
            "route",
            10
          ],
          "destination": [
            "set10",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set10",
            0
          ],
          "destination": [
            "ui10",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui10",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui10",
            0
          ],
          "destination": [
            "msg10",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg10",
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
            "route",
            11
          ],
          "destination": [
            "set11",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set11",
            0
          ],
          "destination": [
            "ui11",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui11",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui11",
            0
          ],
          "destination": [
            "msg11",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg11",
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
            "route",
            12
          ],
          "destination": [
            "set12",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set12",
            0
          ],
          "destination": [
            "ui12",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui12",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui12",
            0
          ],
          "destination": [
            "msg12",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg12",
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
            "route",
            13
          ],
          "destination": [
            "set13",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set13",
            0
          ],
          "destination": [
            "ui13",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui13",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui13",
            0
          ],
          "destination": [
            "msg13",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg13",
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
            "route",
            14
          ],
          "destination": [
            "set14",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set14",
            0
          ],
          "destination": [
            "ui14",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui14",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui14",
            0
          ],
          "destination": [
            "msg14",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg14",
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
            "route",
            15
          ],
          "destination": [
            "set15",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set15",
            0
          ],
          "destination": [
            "ui15",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui15",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui15",
            0
          ],
          "destination": [
            "msg15",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg15",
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
            "route",
            16
          ],
          "destination": [
            "set16",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set16",
            0
          ],
          "destination": [
            "ui16",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui16",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui16",
            0
          ],
          "destination": [
            "msg16",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg16",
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
            "route",
            17
          ],
          "destination": [
            "set17",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "set17",
            0
          ],
          "destination": [
            "ui17",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "applygate",
            0
          ],
          "destination": [
            "ui17",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "ui17",
            0
          ],
          "destination": [
            "msg17",
            0
          ]
        }
      },
      {
        "patchline": {
          "source": [
            "msg17",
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
