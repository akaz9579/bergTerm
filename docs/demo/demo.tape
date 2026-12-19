# Demo recording for Terminal Lite. Render with: vhs docs/demo/demo.tape (from the repo root)
Output docs/demo/terminal_lite_demo.mp4
Output docs/demo/terminal_lite_demo.gif

Set Shell "bash"
Set FontSize 16
Set Width 1600
Set Height 900
Set Padding 16
Set TypingSpeed 60ms
Set Theme "Builtin Dark"

Hide
Type "rm -rf user && clear"
Enter
Sleep 500ms
Show

Type "./build/terminal_lite"
Sleep 500ms
Enter
Sleep 8s

# Move through the watchlist; the quote and chart follow the selection
Type "j"
Sleep 700ms
Type "j"
Sleep 700ms
Type "j"
Sleep 1500ms

# Quote and chart for a symbol
Type "/"
Sleep 300ms
Type "quote NVDA"
Sleep 400ms
Enter
Sleep 4s

# Company profile
Type "/"
Sleep 300ms
Type "des NVDA"
Sleep 400ms
Enter
Sleep 5s
Type "j"
Sleep 500ms
Type "j"
Sleep 500ms
Type "j"
Sleep 1500ms
Escape
Sleep 1s

# Financials
Type "/"
Sleep 300ms
Type "fa NVDA"
Sleep 400ms
Enter
Sleep 5s
Escape
Sleep 1s

# Analyst ratings
Type "/"
Sleep 300ms
Type "anr NVDA"
Sleep 400ms
Enter
Sleep 5s
Escape
Sleep 1s

# Market overview
Type "/"
Sleep 300ms
Type "mkt"
Sleep 400ms
Enter
Sleep 6s
Escape
Sleep 1s

# Trade: the portfolio panel updates right away
Type "/"
Sleep 300ms
Type "buy NVDA 5"
Sleep 400ms
Enter
Sleep 3s

# Watchlist
Type "/"
Sleep 300ms
Type "watch add tech NVDA"
Sleep 400ms
Enter
Sleep 3s

# Undo twice: the watchlist change, then the buy
Type "u"
Sleep 2500ms
Type "u"
Sleep 3s

# Help screen
Type "?"
Sleep 4s
Escape
Sleep 1s

Type "q"
Sleep 1s
