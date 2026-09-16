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
      1080,
      900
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
          "text": "GENMDDJ instrument bank",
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
          "text": "32 factory instruments \u00b7 256 slots per object \u00b7 bank and channel sounds save inside the Max patch",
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
          "id": "piano",
          "maxclass": "message",
          "patching_rect": [
            25,
            130,
            235,
            27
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
            285,
            130,
            235,
            27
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
      },
      {
        "box": {
          "id": "bass",
          "maxclass": "message",
          "patching_rect": [
            545,
            130,
            235,
            27
          ],
          "text": "preset 0 16",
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
          "id": "list",
          "maxclass": "message",
          "patching_rect": [
            805,
            130,
            235,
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
          "id": "edit",
          "maxclass": "message",
          "patching_rect": [
            25,
            190,
            300,
            27
          ],
          "text": "ch 0 op 2 attack 19",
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
          "id": "store",
          "maxclass": "message",
          "patching_rect": [
            355,
            190,
            300,
            27
          ],
          "text": "storepreset 2 32",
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
          "id": "recall",
          "maxclass": "message",
          "patching_rect": [
            685,
            190,
            345,
            27
          ],
          "text": "preset 0 32",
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
          "id": "explain",
          "maxclass": "comment",
          "patching_rect": [
            25,
            235,
            1005,
            65
          ],
          "text": "Choose a factory sound, edit it, store channel 2 into slot 32, then recall slot 32.\nSaving this Max patch embeds the bank and edited channel sounds. Reopening starts with notes off.",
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
          "id": "import",
          "maxclass": "message",
          "patching_rect": [
            25,
            320,
            480,
            27
          ],
          "text": "importpreset 33 \"bass.gmi\"",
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
          "id": "export",
          "maxclass": "message",
          "patching_rect": [
            535,
            320,
            495,
            27
          ],
          "text": "exportpreset 32 \"/tmp/genmddj-custom.gmi\"",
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
          "id": "paths",
          "maxclass": "comment",
          "patching_rect": [
            25,
            365,
            1005,
            65
          ],
          "text": "Edit file paths before clicking. Imports also search Max\u2019s search path. Import fills a slot; preset recalls it.\nImports/exports report success in the Max Console. SSG-EG settings stay in the bank but cannot be exported as GMI.",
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
          "id": "on",
          "maxclass": "message",
          "patching_rect": [
            25,
            455,
            300,
            27
          ],
          "text": "midinote 1 60 100",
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
            355,
            455,
            300,
            27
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
            515,
            1005,
            32
          ],
          "text": "genmddj.ym2612~"
        }
      },
      {
        "box": {
          "id": "gainlabel",
          "maxclass": "comment",
          "patching_rect": [
            25,
            580,
            300,
            27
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
            355,
            580,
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
            635,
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
            635,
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
            695,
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
            690,
            900,
            65
          ],
          "text": "Set gain, then enable audio. Recall changes the sound without retriggering.\nRegion, global LFO, current pitches and MIDI velocities remain independent of the bank.",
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
          "id": "factory",
          "maxclass": "message",
          "patching_rect": [
            25,
            785,
            320,
            27
          ],
          "text": "readbank factory",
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
          "id": "reload",
          "maxclass": "message",
          "patching_rect": [
            365,
            785,
            320,
            27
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
          "id": "folder",
          "maxclass": "message",
          "patching_rect": [
            705,
            785,
            320,
            27
          ],
          "text": "readbank \"/full/path/to/bank\"",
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
          "id": "foldernote",
          "maxclass": "comment",
          "patching_rect": [
            25,
            835,
            1005,
            55
          ],
          "text": "Folder GMI files load in natural alphanumeric order, starting at slot 0. Edit the folder path before loading.\nreadbank replaces the bank; playing voices keep their sound until preset recall. Saved patches embed their bank.",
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
      },
      {
        "patchline": {
          "source": [
            "bass",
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
            "list",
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
            "edit",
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
            "store",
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
            "recall",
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
            "import",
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
            "export",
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
            "factory",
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
            "reload",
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
            "folder",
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
