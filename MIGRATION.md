# SHAI ULTRA launcher migration

This branch uses AstralV39 `99439e86c275bca3631fda4e4602710e851be5a2` as its base. The reference is NPC `optimized/SHAICOM` at `563dab028817796950a04dbafdd1702539f23fe7`. The remote AstralV39 main branch was checked before editing.

The implemented scope covers the Java launcher interface. Full feature parity with the reference has not been reached.

| Reference feature | AstralV39 implementation | Status |
| --- | --- | --- |
| Responsive launcher frame and scrolling | `LauncherUi`, adapted from `ReleaseUi` | Migrated |
| Press animation and impact artwork | `LauncherUi` | Migrated |
| Progress display | `LauncherUi`, connected to existing progress callbacks | Migrated |
| Background video and lifecycle cleanup | `LauncherUi`, silent playback of a user-selected local video | Adapted |
| Display font and cached decoding | `LauncherFonts`, with Michroma OFL notice | Migrated |
| System reduced-motion preference | Animation preference respected where supported | Migrated |
| Saved launcher appearance | `LauncherPreferences`, reduce-motion override and video preference | Added |
| Edition catalog, remote library updates and verification | Source release service and launcher classes | Outside this launcher UI migration |
| Native glass/clay menu, authentication storyboard and startup atlas | Source ImGui/GLES renderer | Pending, requires a separate rendering port |
| Native UI sounds and music player | Source audio backend and UI integration | Pending |
| Native UI scale, frame rate and theme preferences | Source native profile and renderer | Pending |
| License and release administration | Source server, Java verifier and native enforcement | Outside this launcher UI migration |
| Gameplay manipulation, hooks and anti-detection | Source native runtime | Excluded from this migration |

The launcher now opens a home screen. **Appearance** opens settings and **Continue** begins the existing startup action. Back returns from settings to home, then exits. The existing download, library-load and game-start routines retain their original implementation. No native source is changed.

Video selection uses Android's document picker and saves its read grant. Cancelling leaves the previous selection intact. Replacing or removing a video releases the previous grant. Playback is silent and releases its player while the activity is paused or destroyed. A missing or unsupported video falls back to the black background. Launcher preferences use a separate `launcher_appearance` preferences file.

Font attribution is in `third_party/michroma-OFL.txt`. The font and UI implementation come from the reference paths `src/main/java/com/android/support/LauncherFonts.java` and `ReleaseUi.java`. The supplied launcher font license is retained.

## Validation

`ui-tests` is an isolated Java test project. It compiles all app Java classes against Android 10 APIs and exercises the launcher using Robolectric. It does not run the native build or invoke the existing startup action.

With Maven 3.9 and JDK 17 or 21 installed, run `mvn -f ui-tests/pom.xml test`. Maven Central and Google's Android Maven repository must be reachable. Cloud machines that require a proxy need that proxy configured in Maven settings and in the test JVM.

The suite covers appearance navigation and persistence across activity recreation, document-picker cancellation, release of replaced and removed document grants, home and Back callbacks, progress clamping, late progress after disposal, and small portrait and landscape layout bounds.

All seven Robolectric tests passed on JDK 21 against Android 10, and all app Java sources compiled. `git diff --check` passed.

A device check is still needed for actual video decoding, document permission persistence after a process restart, screen-reader interaction, and the native APK's existing startup flow. No claim of an APK build or on-device validation is made by this migration.
