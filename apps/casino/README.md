# casino

An arcade of seven gambling games for the M5Stack Cardputer ADV. **Play money only: no real money, no network.**

One wallet for all games, saved in NVS (namespace `casino`): start 1000 coins, bet 1..100. Menu and texts in Russian or English (**L**). Statistics: peak balance, biggest win, rounds played, bonuses taken.


![Casino](../../site/screens/casino.png)
| Game | Rules | RTP |
|---|---|---|
| Slots | 3 reels, 5 lines, 777 = x500 (the table from `apps/slots`; the bet is split over 5 lines) | 93.9% (exact) |
| Roulette | European, one zero: a number x36, red / black / even / odd x2, zero loses | 97.3% (exact) |
| Blackjack | hit / stand, dealer stands on 17, blackjack pays 3:2, infinite shoe | 97.6% (1M hands, basic hit/stand strategy) |
| Dice | pass line: 7 wins x2, 11 on the first roll is a push, 2/3/12 lose, otherwise roll for the point | 93.0% (exact) |
| Wheel of fortune | 24 sectors: x0 13, x1 6, x2 3, x3 1, x8 1 | 95.8% (exact) |
| Higher / lower | a card against the next one, a tie loses, payout = 0.94 / probability | 93.5..94.4% for every card and side |
| Scratch card | 3x3, three equal prizes win (x1 .. x100) | 91.0% (exact) |

Odd payouts (3:2 on an odd bet, fractions of higher/lower) are rounded at random, so the expected return stays exact.

Out of coins: ENTER gives a **bonus of 100** once per calendar day (RTC date); without a valid RTC date once per power-on.

Keys: **;** **.** up/down, **,** **/** left/right, **ENTER / SPACE** action, **[** **]** bet (1,2,3,5,10,15,20,25,30,40,50,60,75,100), **DEL** (or `) back, **M** sound, **L** language. In a game: roulette digits type the number; blackjack **H**/**;** hit and **S**/**.** stand; higher/lower **;** and **.**; scratch **A** reveals all. Keys with Fn are not used (Fn+- and Fn+= belong to the shared volume). A round cannot be left until it ends.

Sound goes through one function, `playTone` in `src/main.cpp`.

## Build and test

```sh
pio run                 # firmware
pio test -e native      # rules, RTP of every game (1M rounds), whole-app walks, drawing bounds
tools/screens/render.sh out.png 16   # PNG of sample screens (needs Google Chrome)
```
