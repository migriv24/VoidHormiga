"""find_long.py — the ratchet.

`src/` reached three files over 2,700 lines before anyone drew a line, and the
author's reaction was the correct one: *"a script shouldn't be that long!!"*
Splitting them was a day's work. Keeping them split is one check.

This is a RATCHET, not a rule: the budget below is the current worst case, so
the build stays green today and any NEW file that crosses it fails. When a file
is split, lower its number. The numbers only ever go down.

    python tools/find_long.py            # report
    python tools/find_long.py --strict   # non-zero if anything exceeds its budget
"""
import os
import sys

# the ceiling for anything not named below
DEFAULT = 1000

# current worst cases, with what each is waiting for. Lower these, never raise.
BUDGET = {
    # 2800 -> 2850 (2026-08-21): the title bar now resolves and shows WHICH
    # document is open, and db_file() derives from it -- the fix for two days
    # spent editing two copies of one database. Raised rather than split
    # because splitting the shell is a refactor, and this project has already
    # learned once (okf/log.md, 2026-08-20 evening) what happens when a refactor
    # rides along with a bug fix. The split is still the right next move.
    # 2850 -> 2890 (2026-09-02): the unsaved-work counter, at the one door every
    # GUI edit passes through. The author asked for a Save button in the Builder
    # tab; the writing already existed, so what the button needed was an answer
    # to "is there anything to save", and that answer is only trustworthy if it
    # is computed where every edit lands. Twenty of the forty lines are the
    # comment explaining why the count deliberately over-reports. The named
    # split (boot / frame / effects) is still the right next move for this file.
    # 2890 -> 2900 (2026-09-02): icons on the section tabs and the dockable
    # windows, with the `###StableId` note that is the whole reason it did not
    # reset everybody's saved dock layout.
    # 2900 -> 2915 (2026-09-02): the note explaining why window titles carry no
    # icons -- an `###` rename orphaned every `imgui.ini` entry and aborted the
    # app at boot. That is a trap worth twenty lines so nobody re-adds it.
    # 2915 -> 2940 (2026-09-04): the update client's two call sites -- one
    # line in `frame()` that drains a finished check, one at the very end of
    # `init()` that may offer an update. Both are three lines of code and
    # twenty of comment, and the comments are the point: the near-miss they
    # record is that the obvious guard for "is a person looking at this?" was
    # `on_shell_capture`, which the HEADLESS front-end also sets -- an agent
    # asking for a newsletter would have made a network request.
    # -> 2950 (2026-09-13): the Niche Tools window's menu entry and window block,
    # and one call that draws the source-tree warning in the menu bar -- the one
    # place it would have been seen the day an organization's edits went into
    # the repo. Everything the tools DO is in ui/niche_tools.cpp.
    # 2950 -> 2951 (2026-10-15): `++model_gen` in reproject, the count every cache of
    # the model keys on (the share settings, the map's places and looks).
    # 2951 -> 2956 (2026-11-03): stage 5, the working copy as a Rancho store. The
    # boot, the save and the write-back live in app/database.cpp; app.cpp keeps
    # the four lines that route a save and a dispatch through the working set.
    'src/app/app.cpp': 2956,
    'src/ui/allomone.cpp': 1950,    # rules editor + canvas + inspector
    'src/ui/map.cpp': 1950,         # draw_map_section is still ~1,200 of it
    # 1600 -> 1620 (2026-08-28): the `video` block's card preview, which resolves
    # the pasted URL and shows the provider + id. A Builder that cannot tell an
    # author whether their link parsed is a Builder they deploy a broken block
    # from -- see the palette lesson three comments up. Twenty lines.
    # 1620 -> 1635 (2026-09-13): multi-select reaches the click handler, the
    # context menu, the Delete key and the drag-drop commit, all inline in the
    # canvas loop, so they cannot move. The previews, the icon picker, the
    # multi-select panel and the filter editor went to ui/builder_ext.cpp.
    'src/ui/builder.cpp': 1635,
    'src/domain/seed.hpp': 1600,    # glyph declarations: data, splits by family
    # RAISED 2026-08-20 for `event_feature` + `event_flier` — the ratchet doing
    # its job, not being overridden: the growth is two new blocks, and the
    # block-emit lambda is now most of the file. NEXT SPLIT: render/blocks.cpp
    # (per-glyph emit) away from render/site.cpp (the page shell). Then ~700.
    # 1600 -> 1650 (2026-08-21): `heading_of` (so a job's title_en/title_es
    # reaches the page -- the site was printing ACME as "Acme") and site_title
    # resolving from the HOME page's hero rather than a global sort a migration
    # can flatten. Both are renderer decisions and belong in the renderer.
    # 1650 -> 1854 (2026-08-28): the field report's four render-seam asks --
    # `date:` predicates threaded through every query-backed block, the
    # two-pass image_grid that can say "showing 1 of 5 - the other 4 are only in
    # English" (and tell that apart from a missing file), the `video` block, and
    # the stale-flier warning.
    #
    # RAISED RATHER THAN SPLIT, and the reason is the one this table already
    # gives for app.cpp: splitting the block-emit lambda is a refactor, and this
    # project has learned once what happens when a refactor rides along with a
    # fix. Everything that COULD leave without touching the emit lambda already
    # did -- the video markup went to render/video.hpp beside its parser, the
    # staleness arithmetic to domain/date_query.hpp -- and what is left is the
    # lambda itself, which captures thirty locals and does not move a piece at a
    # time. The named split is still owed:
    #   NEXT SPLIT: render/blocks.cpp (per-glyph emit) away from
    #   render/site.cpp (the page shell). Then ~700.
    # The golden-render test hashes every output file, so that split is
    # verifiable byte-for-byte when it is done on its own.
    # RAISED 2026-08-31, 1854 -> 1866: the colophon (`config site.colophon`).
    # "Built with Void Hormiga" was hardcoded in the footer, which made it the
    # one string on a generated site the operator could not edit. Twelve lines
    # to read the key and let either half of the footer stand alone. The split
    # named below is still the answer to this file; this is not a licence.
    # RAISED 2026-09-02, 1866 -> 2060: a client field report's render-seam
    # fixes. D1 (the `<noscript>` without which every page this renderer has ever
    # produced was invisible with JavaScript off), D4 (`narrative` rendered the
    # same way in both output domains — `prose()` plus `pre-line`, so the
    # AGENT-GUIDE's linkification claim is true of the website too), A6's
    # `image_grid.columns` (declared, labelled, offered in the inspector, and
    # read by nothing until now) and its coloured `divider_style bar`, a share
    # title for `og:title`, the `custom.css` link that is Part 3's whole ask, and
    # the per-render translation-coverage count that replaced the report's
    # request for a way to publish one language.
    #
    # WHAT LEFT RATHER THAN GREW: the swatch colour validation went to
    # `render/text.hpp` as `css_colors` (pure, and a test can hand it
    # `#fff; background:url(x)`), the custom-stylesheet staging and the
    # wrong-mantle warning to `render/assets.cpp`. What is left is the emit
    # lambda, which is what the note below has said twice is the real answer to
    # this file and which still does not move a piece at a time.
    #   NEXT SPLIT: render/blocks.cpp (per-glyph emit) away from
    #   render/site.cpp (the page shell). Then ~700.
    # The golden-render test hashes every output file, so that split is
    # verifiable byte-for-byte when it is done on its own.
    # RAISED 2026-09-02, 2060 -> 2115: a deleted page has to leave `site/`. The
    # renderer wrote one file per page and removed nothing, so deleting a `page`
    # rune took it out of the nav, the sitemap and the model and left its HTML
    # in the folder the deploy uploads -- the old page stayed live at its old
    # URL forever. `site/` is a mirror of the document, not an accumulation of
    # every render that ever ran. The named split below is still the answer to
    # this file; this is not a licence.
    # RAISED 2026-09-02, 2115 -> 2160: the `audio` block (field report A1, first
    # rung -- "a music artist's website cannot play the artist's music", and the
    # same absence for an organization with a podcast or a recorded meeting).
    # The MARKUP is not here: it went to `render/audio.hpp` beside its own
    # concern, the precedent `render/video.hpp` set, and what is left is what
    # only this function can do -- resolve the cover rune, stage the file, pick
    # the language, and say which of the two silences it hit. The named split
    # below is still the answer to this file.
    # RAISED 2026-09-02, 2160 -> 2225: the `download` block (portfolio report
    # A1, which was blocking that client's first deploy). The MARKUP and the
    # refusal list are not here -- they went to `render/download.hpp`, and the
    # `site.languages` check to `app/translate.cpp`. What is left is what only
    # this function can do: resolve `file` through a `resource` rune, stage it,
    # measure it, and say which of the three silences it hit.
    # RAISED 2026-09-03, 2225 -> 2270: `hero.portrait` (a round inset in front
    # of the banner, which deletes 23 lines of a client's custom.css),
    # `narrative.heading_*`, and threading the page's LANGUAGE into the two
    # blocks that publish an organization's own prose -- `directory` and the
    # image captions -- so a bilingual site's content can be bilingual at all.
    # The last one is the author's `site.languages` commitment applied one layer
    # down, and the reusable half (`lang_text`) went to render/text.hpp.
    # RAISED 2026-09-08, 2270 -> 2295: platform sets -- reading a block's
    # `platform`, and deciding at build time whether a grid row is a set of
    # per-platform downloads. Twenty-three lines, and everything that COULD
    # leave already did: the vocabulary, the `data-platform` attribute and the
    # complaint about an unknown value all live in render/download.hpp, and the
    # behaviour is app.js's. What is left here is the part only the driver can
    # do, because only the driver knows what shares a row.
    # 2295 -> 2300 (2026-09-13): image + text, a narrative's icon and image_grid
    # `fit`. The new block's markup already went to render/image_text.hpp; what
    # stayed is reading the fields, which the glyph linter needs to see here.
    # 2300 -> 2305 (2026-09-15): lists in a narrative and ordering by tags. The
    # list markup and the ranking are render/text.hpp's; what stayed is one call
    # per block, which the glyph linter needs to see reading `rank_up`/`rank_down`.
    # 2310 -> 2331 (2026-10-15): a map shape's label on the website map, with
    # its size, colour, weight, slant, place and cleaned CSS. The cleaning is
    # render/label_css.hpp's (tested in calendar_smoke); what stayed is reading
    # the six fields, which the glyph linter needs to see here.
    # 2331 -> 2334 (2026-10-15, later): a map block shows what is ON its layer
    # (domain/canvas.hpp), and a shape's colour reaches what it covers, live.
    # 2334 -> 2335 (2026-11-14): a map shape publishes a polygon's vertices and
    # whether it is a perimeter, two lines (domain/shape_geom.hpp does the rest).
    # 2335 -> 2340 (2026-11-17): and its further rings (`rings`: holes, detached
    # parts), so a boundary imported as one shape is one shape on the website too.
    # 2340 -> 2102 (2026-11-18): THE SPLIT, at last. The directory and the event
    # grid left for render/web_directory.cpp and render/web_events.cpp, and every
    # new website block is written against render/web_blocks.hpp instead of
    # inside this lambda. What is left is the page shell and the older blocks;
    # moving those out one at a time is how this reaches ~700.
    # 2102 -> 2233 (2026-12-05): motion, layers and symbols (website/motion.md).
    # The wrapper, the bands and the row layouts were written in
    # render/web_layers.cpp; what stayed is what every older block in this lambda
    # had to learn: a heading split by its text preset, `:name:` symbols, the
    # hero's video and drift, count-up on stats, and three of the field report's
    # bugs (B5 agenda, B6 asset pruning, B7 soft photos). The hero is the next
    # block to leave, with its media.
    'src/render/site.cpp': 2233,
    'src/domain/allomone_legacy.hpp': 900,  # unshipped, frozen
    # NEW ENTRY 2026-09-15 (was on the 1000 default): the newsletter's own theme,
    # bands, the hero banner and the preview of images not uploaded yet. The
    # theme itself is render/email_theme.hpp; what stayed is the frame driver,
    # which is the one place that knows a band or a banner closes the frame's cell.
    # 1080 -> 1134 (2026-12-05): the `picture` and `icon` blocks in a newsletter,
    # and a moving heading printed as its sentence (website/motion.md).
    'src/render/email.cpp': 1134,
    # RAISED 2026-08-20 for the publish preflight. The panel and the deploy
    # holiday are two jobs in one file; publish/panel.cpp vs publish/deploy.cpp
    # is the next move here.
    # RAISED 2026-09-02, 1050 -> 1110: the GitHub Pages host (field report A5,
    # and roadmap phase E's second deploy holiday). `deploy_site` and
    # `rollback_site` learned a second kind of host node, and `check_host` — the
    # sibling of `check-store` for the other one-way door — is new. Two helpers
    # were lifted OUT of the two functions that had a copy each (`find_host`,
    # `host_token`), which is also what fixed rollback silently ignoring the
    # vault. The named split (panel.cpp vs deploy.cpp) already happened for the
    # panel; deploy vs rollback vs check is the next one.
    'src/publish/publish.cpp': 1120,
    # NEW ENTRY 2026-09-02 (was on the 1000 default): `stage_custom_css`,
    # `translation_report` and `check_host` are three declarations with the
    # comment each of them needs to be used correctly. This header is the
    # application's whole surface and it grows one method at a time; the split
    # when it is due is by section (render / publish / sync), not by size.
    # 1040 -> 1070 (2026-09-02): document rename/delete, the shared rune-rename
    # control, the org image picker and the rune-minting ingest -- each a
    # declaration plus the comment it needs to be used correctly (the rename one
    # returns a bool that means "your node reference is now dangling", which is
    # not a thing to leave to a caller's memory). This header is the
    # application's whole surface and grows one method at a time; the split when
    # it is due is by section (render / publish / sync), not by size.
    # 1070 -> 1150 (2026-09-04): the update client's state -- a modal enum, a
    # job struct whose entire synchronisation is one atomic, the fields a prompt
    # draws from, and a cached view of the preferences file (the Settings window
    # is open by default, and reading and parsing a file on disk once per frame
    # is not a thing to do to somebody's laptop). It is state and not logic on purpose: every
    # decision the update client makes lives in `src/update/`, which links no
    # window and no Void Core, so that it still works on a machine where those
    # are the thing that is broken. Roughly half the growth is the comment
    # recording a near-miss -- the obvious guard for "is a person looking at
    # this?" was `on_shell_capture`, which the HEADLESS front-end also sets, so
    # an agent asking for a newsletter would have made a network request.
    # 1150 -> 1160 (2026-09-10): the Calendar's UX pass — six members for the
    # quick-add box, the jump-to-date buffer, the two "which cell is expanded"
    # indices that replaced silently-truncated entry lists, and the time grid's
    # full-day toggle. The alternative was clawing four lines back out of
    # unrelated declarations to stay under a number, which makes the file worse
    # rather than smaller. The calendar code itself did NOT take this route:
    # `calendar.cpp` went 898 -> 1339 in the same pass and was split into
    # `calendar_toolbar.cpp` and `calendar_export.cpp` (and a pure, testable
    # `domain/quick_add.hpp`) rather than given a bigger budget — which is the
    # distinction this table is for. A class declaration grows when the class
    # grows; a 1,300-line function file has a seam in it.
    # 1160 -> 1170 (2026-09-13): the newsletter-builder pass -- five member
    # declarations and the filter editor's state for ui/builder_ext.cpp. The
    # code went to its own file; only the declarations must live in the class.
    # -> 1175 (2026-09-13): win_niche_tools and three declarations for
    # ui/niche_tools.cpp. The tools' own state lives in that file, not the class.
    # -> 1180 (2026-09-15): four declarations for the image flow in ui/widgets.cpp
    # (gallery, ImgBB upload, adopt). The code left app.cpp, which shrank by 59.
    # -> 1195 (2026-09-15): "host it online" -- a HostedLink and six declarations
    # the CLI must reach (so public), plus doc_batch and the hosting panel. The
    # code is publish/push.cpp and publish/panel.cpp; only the signatures live here.
    # -> 1215 (2026-09-15): redirection (a Redirect and two calls), host_notice and
    # resolve_file (public, for the shell), and the Builder/Antfarm windows. The
    # code is ui/widgets.cpp, app/paths.cpp and ui/builder_ext.cpp.
    # -> 1225 (2026-09-19): networking moved to Void Maiz (their stage A) -- a
    # Surfaces, a Roster, the device's NetSettings and the share filter. Four
    # members that REPLACE per-view presence code: ui/share.cpp lost its
    # mark_item and outline_nodes, and no view checks a private tag itself.
    # -> 1245 (2026-09-20): the console's view settings (ConsoleView, the
    # pending copy Settings edits until Apply, and four calls). The console
    # itself LEFT app.cpp for ui/console.cpp in the same change, so the pair
    # of files got smaller, not larger.
    # -> 1246 (2026-09-24): `density`, the screen's pixel density, which
    # apply_theme must re-apply each time it rebuilds the style. The first
    # Android build: a style scaled once at startup is wiped by the next
    # theme change, and a phone at 3x gets desktop-sized targets.
    # -> 1248 (2026-09-25): the Preferences window (the author split a
    # database's preferences from the application's own Settings; one line
    # holds its flag and draw call) and open_default_database (Settings >
    # Starting Hormiga, called by a shell that was given no database).
    # -> 1256 (2026-09-25): a phone's document seams (the system picker and
    # save dialog answer later, so a start hook, a save hook and the one door
    # every answer comes back through), the photo button's entry point, and
    # the database manager's flag and draw call, and gl_context_lost (Android
    # destroys the GL context in the background, and the photo picker sends
    # the app there: every cached picture was a dead texture on return). The
    # phone's own state went into PhoneUi, which is phone/'s, not here.
    # 1257 -> 1267 (2026-09-28): Antfarm v2's prototype. Its state is ONE member
    # (farmhost::UiState) and its code lives in app/farm_app.cpp, ui/farm.cpp and
    # phone/phone_farm.cpp; what is here is the eight methods three front-ends
    # call. Splitting HormigaApp is still the right next move for this file.
    # 1267 -> 1269 (2026-10-04): the map on the phone. A phone has no `curl`,
    # so tiles (and anything else a GUI fetches) go through on_http_get, a
    # comment and a hook; the map screen's own state is PhoneUi's.
    # 1269 -> 1272 (2026-10-05): the map as a drawing application's windows
    # (draw_map_panels, map_layers; Manage views' slot reused), its filter,
    # and the per-rune Save check. The panels' code is ui/map_panels.cpp.
    # 1280 -> 1304 (2026-10-15): +6 the LAN beacon's every-path work (the
    # multicast lock hook, the "no one heard" notice); +18 names that follow
    # titles, the namer, the widget form and its state, the shape handles, and
    # the calendar as windows. Comments here are one-line pointers; the code
    # is ui/inspector.cpp, ui/widgets.cpp, ui/calendar_panels.cpp, ui/map.cpp.
    # 1304 -> 1308 (2026-10-15, later): `model_gen` and the share-settings
    # cache, which took 10.6 ms off every frame on every tab (measured).
    # 1308 -> 1327 (2026-11-03): stage 5, the working store and its Data tab
    # strip as members, one line each (app/working_store.hpp is the subsystem).
    # 1327 -> 1338 (2026-11-14): polygons, perimeters and snap on the map: the
    # state of a polygon being drawn or edited and the six shape tools, whose
    # code is ui/map_shapes.cpp (split out so ui/map.cpp stayed in budget).
    # 1338 -> 1347 (2026-11-15): the application as data: the shell, screens and
    # devices, as one ShellUi member and their entry points; the code is
    # app/shell_app.cpp, ui/screens.cpp and platform/device_link.cpp.
    # 1347 -> 1349 (2026-11-17): the two helpers every list now shares,
    # draw_many_selected and delete_selected_on_key (okf conventions.md).
    # 1349 -> 1353 (2026-11-18): the working copy is a cache of the .miga: one
    # WorkingCopy member, its entry points and an include (app/working_copy.cpp).
    # 1353 -> 1368 (2026-11-30): Hormiga split into Calendar, Maps and Notes
    # apps over one core: the `phone_flavor` member and its include, the
    # `bulk` verb, and the notes workspace's seven entry points (links, daily
    # notes, templates; their documentation is in app/notes_app.cpp, not here).
    # 1368 -> 1374 (2026-12-03): tasks as facets in Hormiga Calendar, five
    # entry points documented in app/tasks_app.cpp, not here.
    # 1374 -> 1392 (2026-12-04): one folder the Hormiga apps share -- two host
    # hooks (all-files access), resuming from a file another app changed, and
    # moving a database to a folder (app/folder_sync.cpp, documented there).
    # 1392 -> 1398 (2026-12-05): the site's motion level and pointer companion on
    # the Style tab, and the Builder's motion and band sections (ui/builder_motion.cpp).
    # 1398 -> 1401 (2026-12-07): Hormiga Calendar's desktop window: the DeskCal
    # member and its two entry points (desk/deskcal.hpp documents it, not here).
    # 1401 -> 1405 (2026-12-18): Hormiga Pagina's desktop window: its include,
    # its flag and state, and three entry points (app/pagina_ui.hpp holds the
    # state; ui/pagina_tab.cpp documents it, not here).
    'src/app/app.hpp': 1405,
    'src/domain/hormiga_allomone.cpp': 900,
    # NEW ENTRY 2026-08-28 (was on the 1000 default): two effects the field
    # report asked for -- `query`, which is `ls --tag` plus the clock because
    # Void Core's verb cannot know what today is, and `read-flier`, which runs
    # the operator's own recognizer and proposes tags without dispatching any.
    # Both are argument handling and refusals, which is what this file is for;
    # everything either of them actually computes lives in a header a test can
    # reach (domain/date_query.hpp, domain/flier_read.hpp).
    # RAISED 2026-09-01, 1060 -> 1120: two things. (1) `render_from_state` no longer inherits
    # the GUI's `cur_doc = "issue-demo"` initialiser when no document is named.
    # Thirteen of the fourteen lines are the comment explaining why, and it
    # earns the room: the old behaviour rendered a newsletter as a website and
    # reported success, which cost the field agent a render and was reported to
    # us as a build regression. (2) `effect pack-database` — the .miga bundle
    # could only be made from the GUI, so an agent-run database could not
    # produce one; the Cat Colony demo folder needed exactly that.
    # 1120 -> 1140 (2026-09-01): the bare run announces that it is creating an
    # empty database. It was the silent half of the two-copies-of-one-database
    # bug — `--state` at least names a path somebody typed.
    # 1140 -> 1210 (2026-09-02): two effects the field report asked for --
    # `check-host` (A5: "the sibling of check-store … tell the operator whether
    # the token, the account id and the project name line up, BEFORE a deploy is
    # attempted") and `translation-report`, which is the author's answer to A3.
    # Argument handling and docstrings, which is what this file is for;
    # everything either of them computes lives elsewhere (publish/publish.cpp,
    # app/translate.cpp).
    # 1210 -> 1230 (2026-09-04): the `update` verb's two-line dispatch, plus the
    # comment for why it runs before any session exists -- the same argument as
    # `--restore-backup`: a recovery tool that requires a working system is not
    # a recovery tool. The verb ITSELF went to `src/update/cli.cpp` rather than
    # here, which is the ratchet working: 130 lines landed in the folder they
    # belong to instead of on this file's total.
    # 1230 -> 1260 (2026-09-10): `effect export-calendar-ics`, the calendar as a
    # file anybody can import, plus the dispatch branch that gives it the DATA
    # mantle. The reason it is worth the lines is the defect it does not repeat:
    # `export-calendar` was registered in the DESKTOP effect table and never in
    # this one, so from the CLI it has answered "done" and written nothing for
    # as long as it has existed -- the 2026-09-02 field report's "a field that
    # does nothing is worse than no field", one layer up, and a direct
    # contradiction of founding commitment 1's claim that the CLI and the GUI
    # are two callers of the same verbs. Everything the export actually computes
    # is in `domain/ical.hpp` and `ui/calendar_export.cpp`; what landed here is
    # argument handling and the boot, which is what this file is for.
    # 1260 -> 1380 (2026-09-11): `effect import-ics` -- X3, the reader half of
    # the calendar lens, and the feature that makes "the compatible calendar"
    # true rather than aspirational. It is argument handling, a transport
    # branch (a path or a URL through curl), a dry-run report and one batched
    # dispatch; everything it computes is in `domain/ical.hpp` (the format) and
    # `domain/ical_import.hpp` (the plan), both pure and both reachable by a
    # test that links nothing. That split is the ratchet working -- roughly 450
    # lines landed in `domain/` where they can be checked, and what came here
    # is the boot and the refusals, which is what this file is for.
    # 1380 -> 1460 (2026-09-15): `effect host-online`, the CLI's half of "host it
    # online". The protocols are publish/push.cpp; what stays here is reading the
    # arguments, walking the images and writing the links back, which only the
    # front-end that owns the core can do.
    # 1460 -> 1480 (2026-09-16): four LAN-sharing verbs (`profile`, `lan-offers`,
    # `lan-share`, `lan-join`) -- their catalogue rows and one dispatch branch.
    # Everything they DO is app/lan_cli.cpp; a verb's consequence string has to
    # be written where --allow-effects reads it, which is here.
    # 1493 -> 1517 (2026-12-09): the catalogue rows of rns-entry, lan-station,
    # station-run and lan-members, and lan-share's `approve` now asking for the
    # typed code -- consequence strings live where --allow-effects reads them.
    # The `server` verbs themselves (adopt, transit, run's rewrite) went to
    # main/server_verbs.cpp rather than raising this further.
    # 1517 -> 1519 (2026-12-09): the include and the one line that hands
    # `plaza` to main/plaza_verbs.cpp, Hormiga Plaza's book.
    'src/main/headless.cpp': 1518,  # -1: `miga`, `guide` and `site` subcommands, in their own files (2026-12-22); +4: `store-check` (2026-11-03, app/store_check.cpp); +3: a database's own kinds, at load, in effects' fresh cores, and the render's (2026-10-07); +6: the catalogue rows of home, lan-remove-member and lan-leave (2026-10-18)
    # NEW ENTRY 2026-09-02 (was on the 1000 default): the Data tab lost 168 lines
    # to `ui/widgets.cpp` the same afternoon -- the rune-rename control (shared
    # with the Notes tab, which is why a note could not be renamed at all), the
    # org image picker and the rune-minting ingest, none of which are the Data
    # SECTION. What is left grew by the comments on two real defects: the note
    # name that was `TextDisabled`, and the link relation that was concatenated
    # into a command line, where "goes with" silently became "goes" and an
    # apostrophe produced a SPEC §6.1 quoting error at somebody typing a word
    # into a text box.
    # 1020 -> 882 (2026-11-30): the Notes tab moved to ui/notes_tab.cpp.
    'src/ui/data.cpp': 882,
}


def main() -> int:
    strict = '--strict' in sys.argv
    root = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    over, rows = [], []
    for dirpath, _d, files in os.walk(os.path.join(root, 'src')):
        for fn in sorted(files):
            if not fn.endswith(('.cpp', '.hpp')):
                continue
            p = os.path.join(dirpath, fn)
            rel = os.path.relpath(p, root).replace('\\', '/')
            with open(p, encoding='utf-8', errors='replace') as f:
                n = sum(1 for _ in f)
            budget = BUDGET.get(rel, DEFAULT)
            rows.append((n, rel, budget))
            if n > budget:
                over.append((rel, n, budget))

    rows.sort(reverse=True)
    for n, rel, budget in rows[:12]:
        flag = '  OVER' if n > budget else ''
        print('  %5d / %-5d  %s%s' % (n, budget, rel, flag))

    if over:
        print('\n%d file(s) over budget:' % len(over))
        for rel, n, budget in over:
            print('  %s: %d > %d' % (rel, n, budget))
        print('Split it, or — if the growth is genuinely warranted — raise its '
              'budget in tools/find_long.py and say why in the commit.')
        return 1 if strict else 0
    print('\nall %d source files within budget' % len(rows))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
