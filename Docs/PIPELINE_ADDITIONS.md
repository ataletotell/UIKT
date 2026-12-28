# UIKT pipeline additions

Additive API added for the UI pipeline (gaps G1, G2, G3, G9, G10). Nothing existing changed; every new property defaults to the old behaviour.

## UELMTButton (ELMTButton.h)

```cpp
enum class EELMTState : uint8 { None=0, Focused=1<<0, Selected=1<<1, Locked=1<<2, New=1<<3 };  // bitflags

void SetStateFlag(EELMTState State, bool bSet);
bool HasStateFlag(EELMTState State) const;
int32 GetStateFlags() const;
void NotifyFocus(bool bFocused);                 // manual fallback; Focused is normally automatic

FText LockHint;
FOnELMTButtonStateChanged OnStateChanged;        // (int32 NewFlags)
FOnELMTLockedActivated    OnLockedActivated;     // (FText Hint)
```

- `Focused` follows the underlying `SButton`'s focus events (bound in `RebuildWidget`; UButton's own `OnReceivedFocus/OnLostFocus` still fire). Keyboard/gamepad focus and mouse focus both count.
- `Locked`: still focusable, but activation fires `OnLockedActivated(LockHint)` and NOT `OnClicked`.
- `UELMTButtonStyle` (optional): `TMap<EELMTState, FSlateBrush> StateBrushes` replaces the Normal brush for the highest-priority set flag (Locked > Selected > Focused > New); `FLinearColor StateTint` multiplies the button BackgroundColor while any flag is set. Empty map / white tint = unchanged visuals.

## Design system (ArnawaComponentStyle / ArnawaStyleBox / ArnawaStyleText)

```cpp
FName UArnawaComponentStyle::StateSuffixRule = ".{state}";
FArnawaBoxStyle  GetBoxForState(FName Variant, FName State) const;
FArnawaTextStyle GetTextForState(FName Variant, FName State) const;
FName            MakeStateVariantName(FName Variant, FName State) const;

void UArnawaStyleBox::SetState(FName NewState);   // also UArnawaStyleText; stored in StyleState
```

Resolution: `Variant + rule(State)` (e.g. `cell.focus`), then `Variant`, then base. With no Variant the bare state name (`focus`) is tried. State `None` = old `GetBox/GetText`.

Overrides that win over the style on every re-apply (so callers need no shadow copies):

| Widget | Fields |
|---|---|
| `UArnawaStyleBox` | `bOverrideColor` + `ColorOverride`, `bOverridePadding` + `PaddingOverride` |
| `UArnawaStyleText` | `bOverrideColor` + `ColorOverride`, `bOverrideFontSize` + `FontSizeOverride` |

## UUiStageImage (UiStageImage.h)

```cpp
void SetStageTarget(UTextureRenderTarget2D* NewTarget);   // resets to placeholder
void NotifyFrameWritten();                                // call once the capture has rendered
bool HasFrame() const;
void ResetStage();
FOnUiStageFirstFrame OnFirstFrame;
FName TestId;
FSlateBrush PlaceholderBrush; FLinearColor PlaceholderColor;
bool bPollRenderTime;   // optional heuristic auto-detect, off by default
```

Shows the placeholder (flat dark box unless `PlaceholderBrush` has a resource) until `NotifyFrameWritten()` is called with a target bound, then swaps in the render target. Verification reads `HasFrame()`.

## TestId

`FName TestId` (category Testing, `ExposeOnSpawn`) on `UArnawaStyleBox`, `UArnawaStyleText`, `UUiStageImage`: same name and type as `UELMTButton::TestId`, found by TEST via reflection (`FNameProperty` named `TestId`, TESTInputSimLibrary.cpp `GetWidgetTestId`), so no TEST change is needed.

## Fixes for the UI library prototype (STOR-273)

### Behaviour changes

| Widget | Change |
|---|---|
| `UELMTProgressBar` | A style asset now draws the fill colour one time. `FillColorAndOpacity` is white. Existing styled bars become lighter. |
| `UELMTTabBar` | A click on an `ELMTButton` child selects that tab. The bar sets the `Selected` flag on the active tab only. |
| `UELMTTabBar` | A tab index counts the `ELMTButton` children only. A bar with no `ELMTButton` child counts all children. |
| `UELMTTabBar` | A removed child keeps the same tab active. If the active tab is removed, `OnTabChanged` fires. |
| `UELMTFocusPanel` | The panel shows its content. Focus goes to the first focusable widget in the content. |
| `UELMTModal` | `Confirm()` and `Cancel()` close the modal. They do not remove it from its parent. |

### UELMTModal

- `Open()` sets the modal `Visible` and focuses `GetInitialFocusTarget()`.
- `Close()` sets the modal `Collapsed`. It gives the focus back only if the focus is in the modal.
- `Confirm()` and `Cancel()` close the modal before the event fires. A handler can open a second modal.
- `IsOpen()` is true when the modal is not `Collapsed` and not `Hidden`.
- `GetInitialFocusTarget()` is virtual. It returns the first focusable widget by default.
- `OnBackRequested` fires on the Slate Back action (Escape or gamepad B). The owner closes the modal.
- If nothing is bound to `OnBackRequested`, the Back action calls `Cancel()`.
- A held Back key acts one time. The modal ignores key repeats.
- Add a modal to a parent or to the viewport before you call `Open()`.
- Set an embedded modal to `Collapsed` in the screen. Then it does not take the focus when the screen opens.

### UELMTButtonStyle colour fields

Set `bUseStyleColors` to `true` to build the button brushes from these fields. The default is `false`.

- `NormalColor`, `HoverColor`, `PressColor`, `DisabledColor`
- `BorderColor`, `BorderWidth`
- `CornerRadii` (top left, top right, bottom right, bottom left)
- `ContentPadding`

These brushes replace the brushes of `CommonButtonStyle`. `StateBrushes` still replace the normal brush for a set flag.

### Tests

The automation tests are in `Source/UMGELMTKit/Private/Tests`. Use the filter `UIKT`.
`UIKT.Modal` needs a game viewport. Run it with `-game`.
