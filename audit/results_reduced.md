# Reduced-game validation of the impossibility rules (raw output)

Every position of the full position graph of each decided game is checked against backward reachability. Excluded games exceeded the state limit; they are not evidence of anything.

## Limit 60,000 positions, seed 1 (`audit_rules reduced 60 8 1`)

| Shape | Games | Excluded (too large) | Decided | Winnable | Positions checked | No event possible | Condemned: structural | Condemned: capacity | Wrong |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 3 columns, 4 ranks, 3 runs/3 suits, 3 deep, 1 deal | 1404 | 0 | 1404 | 264 | 148236 | 56301 | 41476 | 53727 | 0 |
| 3 columns, 4 ranks, 3 runs/3 suits, 2 deep, 2 deals | 1405 | 0 | 1405 | 703 | 1014132 | 373046 | 280728 | 357860 | 0 |
| 3 columns, 3 ranks, 4 runs/2 suits, 2 deep, 2 deals | 1406 | 0 | 1406 | 1196 | 891094 | 174046 | 136260 | 166625 | 0 |
| 3 columns, 5 ranks, 3 runs/3 suits, 3 deep, 2 deals | 1407 | 0 | 1407 | 120 | 373271 | 210934 | 164275 | 202853 | 0 |
| 3 columns, 6 ranks, 2 runs/2 suits, 3 deep, 1 deal | 1408 | 0 | 1408 | 200 | 182870 | 40192 | 31422 | 38192 | 0 |
| 3 columns, 6 ranks, 2 runs/2 suits, 2 deep, 2 deals | 1409 | 0 | 1409 | 526 | 1057730 | 256102 | 208918 | 246536 | 0 |
| 3 columns, 5 ranks, 3 runs/2 suits, 2 deep, 3 deals | 1410 | 2 | 1408 | 781 | 3673262 | 1422366 | 1092837 | 1367144 | 0 |
| 4 columns, 4 ranks, 3 runs/3 suits, 2 deep, 1 deal | 1411 | 854 | 557 | 438 | 10370179 | 369612 | 247597 | 365365 | 0 |
| 4 columns, 4 ranks, 4 runs/2 suits, 2 deep, 2 deals | 1410 | 1099 | 311 | 276 | 6210733 | 507759 | 378208 | 495413 | 0 |
| 4 columns, 4 ranks, 4 runs/4 suits, 3 deep, 1 deal | 1406 | 514 | 892 | 407 | 10520423 | 1053841 | 760049 | 1031242 | 0 |
| 4 columns, 5 ranks, 4 runs/4 suits, 3 deep, 2 deals | 1406 | 707 | 699 | 71 | 5028000 | 2254381 | 1623581 | 2194522 | 0 |
| 4 columns, 6 ranks, 2 runs/2 suits, 2 deep, 1 deal | 1406 | 749 | 657 | 502 | 20771295 | 267825 | 246537 | 262108 | 0 |
| 4 columns, 7 ranks, 4 runs/2 suits, 4 deep, 3 deals | 1406 | 566 | 840 | 7 | 3513453 | 2682297 | 1824945 | 2587596 | 0 |
| 5 columns, 5 ranks, 3 runs/3 suits, 2 deep, 1 deal | 1406 | 1376 | 30 | 0 | 916 | 701 | 488 | 518 | 0 |
| 5 columns, 5 ranks, 4 runs/2 suits, 2 deep, 2 deals | 1405 | 1398 | 7 | 0 | 1886 | 1879 | 1296 | 1325 | 0 |
| 5 columns, 5 ranks, 4 runs/2 suits, 3 deep, 1 deal | 1403 | 1320 | 83 | 0 | 18861 | 15114 | 7157 | 11212 | 0 |
| Total | 22508 | 8585 | 13923 | 5491 | 63776341 | 9686396 | 7045774 | 9382238 | 0 |

## Limit 2,500,000 positions, 5 columns, seed 77 (`audit_rules reduced 75 6 77 2500000 13`)

| Shape | Games | Excluded (too large) | Decided | Winnable | Positions checked | No event possible | Condemned: structural | Condemned: capacity | Wrong |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 5 columns, 5 ranks, 3 runs/3 suits, 2 deep, 1 deal | 44 | 43 | 1 | 0 | 2 | 2 | 2 | 1 | 0 |
| 5 columns, 5 ranks, 4 runs/2 suits, 2 deep, 2 deals | 45 | 44 | 1 | 0 | 363 | 283 | 264 | 199 | 0 |
| 5 columns, 5 ranks, 4 runs/2 suits, 3 deep, 1 deal | 44 | 28 | 16 | 13 | 14715418 | 214233 | 132149 | 202950 | 0 |
| Total | 133 | 115 | 18 | 13 | 14715783 | 214518 | 132415 | 203150 | 0 |
