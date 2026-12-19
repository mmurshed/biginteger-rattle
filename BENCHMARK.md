# Times against the C++ library and GNU MP

`tools/bench.py` made these on an Apple M1 Max, but for [the last section](#on-x86-64), which is from x86-64. **They are not times of Rattle.** The port was compiled by rustc from the same source, since the Rattle compiler needs x86-64 Linux. There, `bazel build //bench` and `tools/bench.py --rattle bazel-bin/bench/bench` time the real thing.

`port` has overflow checks on, as Rattle's Rust dialect has. `port, unchecked` has them off, as proved kernels would run. The C++ library is compiled for the CPU with `-O3`. GNU MP is Homebrew's, whose kernels are in assembly. All libraries compute on the same operands, and the script stops if any two results differ.

What to keep in mind:

- The C++ library draws on hand-tuned kernels for this CPU. The port's loops are portable here: its x86-64 kernels run only in a proved Rattle build, so only the table of kernels at the end has times of theirs.
- `xgcd` makes both coefficients in every library.
- With threads, the port keeps a pool and uses at most three quarters of the cores, here 8 of 10, of which 2 are slow. With all 10, the longest products took up to a fifth less time and the shorter ones more. Only long products use threads. The C++ library has a pool as well, and GNU MP has one thread.
- The C++ library answers small factorials, and prints one-limb numbers, by a shorter path that the port does not have.

## One thread

```
arm64 Darwin, one thread, median of 5 rounds, all results equal. A ratio above 1 is slower.

add (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    8.07 ns          8.34 ns    8.79 ns    26.3 ns                   0.95                   0.32       0.33
           4 x 4    33.9 ns          34.2 ns    32.5 ns    27.6 ns                   1.05                   1.24       1.18
         16 x 16    42.3 ns          43.6 ns      38 ns    29.2 ns                   1.15                   1.49       1.30
         64 x 64     108 ns           111 ns    67.4 ns    44.4 ns                   1.65                   2.51       1.52
     1024 x 1024    1.52 us          1.57 us     679 ns     342 ns                   2.31                   4.58       1.98
   16384 x 16384    25.3 us          25.9 us    10.1 us    5.33 us                   2.56                   4.85       1.90
 262144 x 262144     398 us           411 us     163 us      82 us                   2.52                   5.01       1.99

sub (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    9.34 ns           9.9 ns      18 ns      24 ns                   0.55                   0.41       0.75
           4 x 4    13.7 ns          14.1 ns    11.5 ns    28.2 ns                   1.22                   0.50       0.41
         16 x 16    45.1 ns          44.7 ns    39.2 ns    29.8 ns                   1.14                   1.50       1.31
         64 x 64    88.6 ns          88.3 ns      69 ns    45.9 ns                   1.28                   1.93       1.50
     1024 x 1024    1.08 us          1.11 us     696 ns     343 ns                   1.60                   3.24       2.03
   16384 x 16384    18.2 us          18.7 us    10.6 us    5.31 us                   1.76                   3.51       2.00
 262144 x 262144     307 us           310 us     159 us      82 us                   1.95                   3.78       1.94

mul (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1      10 ns          10.6 ns    8.07 ns    23.6 ns                   1.31                   0.45       0.34
           2 x 2    13.4 ns          13.8 ns    10.9 ns    30.1 ns                   1.26                   0.46       0.36
           4 x 4    50.9 ns          51.6 ns    39.3 ns    37.8 ns                   1.31                   1.37       1.04
           8 x 8     103 ns           102 ns    72.9 ns    72.4 ns                   1.40                   1.41       1.01
         16 x 16     273 ns           267 ns     134 ns     155 ns                   1.99                   1.72       0.86
         32 x 32     892 ns           901 ns     400 ns     440 ns                   2.25                   2.05       0.91
         64 x 64    2.79 us          2.86 us    1.31 us    1.25 us                   2.19                   2.29       1.04
       128 x 128    8.85 us           9.1 us    4.16 us    3.95 us                   2.19                   2.30       1.05
       256 x 256    24.2 us            25 us    13.1 us    11.2 us                   1.90                   2.24       1.18
       512 x 512    80.7 us            83 us    39.4 us    27.4 us                   2.10                   3.03       1.44
     1024 x 1024     231 us           238 us    83.3 us    79.3 us                   2.85                   3.00       1.05
     2048 x 2048     498 us           515 us     178 us     213 us                   2.89                   2.41       0.84
     4096 x 4096    1.05 ms          1.07 ms     389 us     433 us                   2.75                   2.48       0.90
   16384 x 16384    4.75 ms          4.94 ms    1.85 ms    2.19 ms                   2.68                   2.25       0.84
   65536 x 65536    25.5 ms          26.1 ms    8.51 ms    12.2 ms                   3.07                   2.14       0.70
 262144 x 262144     111 ms           114 ms    52.1 ms    65.4 ms                   2.19                   1.75       0.80
     1200 x 1200     286 us           287 us     113 us    94.5 us                   2.54                   3.03       1.19
     2500 x 2500     939 us           964 us     241 us     270 us                   3.99                   3.57       0.89
       1024 x 16    17.6 us            18 us    8.99 us    9.04 us                   2.01                   2.00       0.99
      4096 x 256     401 us           410 us     206 us     158 us                   1.99                   2.59       1.30
    65536 x 2048    17.9 ms          18.7 ms    4.42 ms    4.73 ms                   4.23                   3.95       0.93
 100000 x 100000    52.5 ms          54.7 ms    28.9 ms    19.7 ms                   1.90                   2.78       1.47

sqr (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1    10.3 ns          10.2 ns    7.14 ns    23.6 ns                   1.43                   0.43       0.30
               2    14.7 ns          15.3 ns    9.62 ns    29.9 ns                   1.59                   0.51       0.32
               4    43.4 ns          43.5 ns    41.5 ns    35.6 ns                   1.05                   1.22       1.16
               8    78.8 ns          80.7 ns    66.7 ns    57.1 ns                   1.21                   1.41       1.17
              16     193 ns           192 ns     133 ns     118 ns                   1.45                   1.64       1.13
              32     582 ns           589 ns     356 ns     289 ns                   1.66                   2.04       1.23
              64    1.79 us          1.86 us    1.16 us     858 ns                   1.60                   2.17       1.35
             128    5.74 us          5.91 us    3.68 us    2.78 us                   1.60                   2.13       1.33
             256      19 us          19.5 us    11.1 us    7.89 us                   1.75                   2.47       1.41
             512    58.6 us          60.6 us    28.9 us    20.7 us                   2.10                   2.93       1.40
            1024     163 us           169 us    59.8 us    56.3 us                   2.83                   3.00       1.06
            2048     345 us           364 us     130 us     153 us                   2.80                   2.37       0.85
            4096     723 us           750 us     279 us     283 us                   2.68                   2.65       0.99
           16384    3.28 ms           3.4 ms     1.3 ms    1.53 ms                   2.61                   2.22       0.85
           65536    17.3 ms          17.6 ms    5.94 ms     7.4 ms                   2.97                   2.38       0.80
          262144    75.2 ms            76 ms    46.5 ms    40.7 ms                   1.64                   1.87       1.14

div (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           2 x 1    64.3 ns            69 ns    15.6 ns      48 ns                   4.43                   1.44       0.32
           4 x 2     140 ns           142 ns    50.3 ns      65 ns                   2.82                   2.18       0.77
           8 x 4     176 ns           180 ns    99.9 ns     106 ns                   1.80                   1.70       0.94
          16 x 8     288 ns           289 ns     199 ns     176 ns                   1.45                   1.65       1.13
         32 x 16     596 ns           599 ns     420 ns     337 ns                   1.43                   1.78       1.25
         64 x 32    1.86 us           1.8 us    1.02 us     893 ns                   1.77                   2.02       1.14
        128 x 64    5.58 us          5.57 us    3.13 us     2.7 us                   1.78                   2.06       1.16
       256 x 128    16.7 us          16.9 us    8.72 us     7.7 us                   1.94                   2.19       1.13
       512 x 256    52.7 us          53.3 us    25.8 us    23.6 us                   2.07                   2.26       1.09
      1024 x 512     154 us           155 us    78.3 us      70 us                   1.98                   2.22       1.12
     2048 x 1024     476 us           497 us     238 us     190 us                   2.09                   2.62       1.25
     4096 x 2048    1.42 ms          1.47 ms    1.05 ms     484 us                   1.40                   3.03       2.17
     8192 x 4096    3.85 ms          3.98 ms     2.3 ms    1.16 ms                   1.73                   3.43       1.98
   32768 x 16384    24.3 ms          25.6 ms      11 ms    6.21 ms                   2.32                   4.12       1.77
  131072 x 65536     141 ms           143 ms    53.5 ms    31.4 ms                   2.68                   4.56       1.70
        1024 x 1    4.49 us          5.09 us    4.92 us    3.22 us                   1.03                   1.58       1.53
     1024 x 1000    35.7 us          34.2 us    14.9 us    11.3 us                   2.30                   3.02       1.31
     16384 x 256    3.46 ms          3.36 ms    1.63 ms    1.09 ms                   2.07                   3.08       1.49

divexact (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           4 x 2     113 ns           116 ns    49.1 ns    43.3 ns                   2.37                   2.69       1.13
          16 x 8     127 ns           127 ns     174 ns    70.6 ns                   0.73                   1.80       2.46
         64 x 32     704 ns           697 ns     368 ns     296 ns                   1.89                   2.35       1.24
       256 x 128    11.3 us            11 us    4.98 us    3.86 us                   2.21                   2.85       1.29
      1024 x 512     172 us           172 us    74.3 us    44.3 us                   2.31                   3.88       1.68
     4096 x 2048    1.58 ms          1.61 ms     566 us     370 us                   2.84                   4.35       1.53
   32768 x 16384    19.2 ms          18.9 ms     5.9 ms    5.03 ms                   3.20                   3.75       1.17

gcd (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1     447 ns           428 ns     412 ns     101 ns                   1.04                   4.22       4.06
           4 x 4    1.69 us          1.56 us    1.82 us     897 ns                   0.86                   1.74       2.03
         16 x 16    12.2 us          11.5 us    12.6 us    3.85 us                   0.92                   2.99       3.27
         64 x 64    78.2 us          74.9 us    75.8 us    18.8 us                   0.99                   3.98       4.03
       256 x 256     830 us           799 us     566 us     158 us                   1.41                   5.04       3.57
     1024 x 1024    6.77 ms          6.51 ms    5.34 ms    1.37 ms                   1.22                   4.77       3.91
     4096 x 4096    52.5 ms          50.6 ms    27.3 ms    10.4 ms                   1.85                   4.87       2.63
   16384 x 16384     359 ms           357 ms     155 ms    66.2 ms                   2.30                   5.39       2.34

xgcd (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    1.26 us          1.24 us    2.39 us     223 ns                   0.52                   5.56      10.68
           4 x 4    2.94 us           2.8 us    4.19 us    1.02 us                   0.67                   2.75       4.11
         16 x 16    22.3 us          21.1 us    28.9 us    4.05 us                   0.73                   5.22       7.14
         64 x 64     139 us           138 us     169 us      22 us                   0.82                   6.26       7.67
       256 x 256    1.19 ms          1.18 ms     1.2 ms     211 us                   0.98                   5.59       5.69
     1024 x 1024    8.82 ms          8.51 ms    7.74 ms    1.71 ms                   1.10                   4.99       4.54

powmod (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    4.03 us          3.97 us       1 us     343 ns                   3.96                  11.59       2.93
           4 x 4    36.7 us          35.7 us      20 us    14.2 us                   1.78                   2.51       1.41
           8 x 8     136 us           134 us    72.9 us    47.9 us                   1.84                   2.81       1.52
         16 x 16     603 us           570 us     334 us     259 us                   1.71                   2.21       1.29
         32 x 32    4.54 ms          4.42 ms    2.81 ms    1.74 ms                   1.57                   2.54       1.62
         64 x 64    31.8 ms          30.8 ms    17.9 ms    12.6 ms                   1.72                   2.45       1.42

sqrt (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               2     183 ns           160 ns    40.3 ns      46 ns                   3.96                   3.47       0.88
               4     570 ns           558 ns     172 ns    84.4 ns                   3.25                   6.61       2.04
              16    1.74 us          1.71 us     939 ns     214 ns                   1.82                   8.00       4.39
              64    3.73 us          3.64 us    2.46 us     768 ns                   1.48                   4.74       3.20
             256      16 us          15.5 us    9.91 us    5.65 us                   1.56                   2.73       1.75
            1024     119 us           115 us    63.3 us    49.2 us                   1.81                   2.33       1.29
            4096    1.03 ms           997 us     486 us     399 us                   2.05                   2.49       1.22
           16384    7.63 ms          7.57 ms    3.91 ms    2.55 ms                   1.94                   2.97       1.53

print (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1     252 ns           259 ns    13.7 ns      62 ns                  18.94                   4.19       0.22
               4     623 ns           619 ns     156 ns     156 ns                   3.97                   3.98       1.00
              16    1.79 us          1.84 us     659 ns     812 ns                   2.80                   2.27       0.81
              64    9.53 us          9.63 us     2.8 us    4.27 us                   3.44                   2.25       0.66
             256    70.2 us          70.2 us    26.7 us    27.6 us                   2.63                   2.55       0.97
            1024     619 us           611 us     240 us     211 us                   2.55                   2.90       1.14
            4096    5.38 ms          5.34 ms    2.02 ms    1.65 ms                   2.64                   3.23       1.22
           16384    40.4 ms          40.2 ms    13.1 ms    11.4 ms                   3.05                   3.52       1.15

parse (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1     116 ns           114 ns    52.6 ns    56.8 ns                   2.17                   2.01       0.93
               4     346 ns           331 ns     115 ns     132 ns                   2.88                   2.51       0.87
              16     983 ns           865 ns     474 ns     419 ns                   1.83                   2.07       1.13
              64    5.32 us          4.89 us    3.36 us    2.01 us                   1.45                   2.43       1.67
             256    42.1 us          40.3 us    20.5 us      14 us                   1.97                   2.87       1.46
            1024     364 us           357 us     149 us     102 us                   2.40                   3.51       1.46
            4096    2.81 ms          2.81 ms     978 us     754 us                   2.87                   3.72       1.30
           16384    17.2 ms            17 ms    5.63 ms    4.92 ms                   3.02                   3.46       1.15

factorial (n)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
              20     373 ns           368 ns    1.24 ns    24.9 ns                 296.87                  14.75       0.05
             100    1.42 us          1.42 us     315 ns     115 ns                   4.50                  12.35       2.74
            1000    19.5 us          18.6 us    5.57 us    2.82 us                   3.35                   6.61       1.97
           10000     655 us           655 us     203 us     142 us                   3.22                   4.62       1.43
          100000      23 ms          22.7 ms    4.55 ms    4.52 ms                   4.99                   5.03       1.01

binomial (n, k)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
        100 x 50     958 ns           947 ns     366 ns      72 ns                   2.59                  13.15       5.08
      1000 x 500    6.56 us          6.58 us    2.17 us    1.41 us                   3.03                   4.67       1.54
    10000 x 5000      66 us          66.9 us    25.9 us      11 us                   2.59                   6.09       2.35
  100000 x 50000       1 ms           980 us     497 us     290 us                   1.97                   3.38       1.72
```

## With threads

```
arm64 Darwin, all threads, median of 5 rounds, all results equal. A ratio above 1 is slower.

mul (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    10.5 ns          10.5 ns       8 ns    28.2 ns                   1.31                   0.37       0.28
           2 x 2    13.8 ns            14 ns    11.2 ns    32.1 ns                   1.25                   0.44       0.35
           4 x 4    52.7 ns          51.5 ns    40.4 ns    39.8 ns                   1.28                   1.30       1.02
           8 x 8     105 ns           102 ns    75.1 ns    76.3 ns                   1.35                   1.33       0.98
         16 x 16     274 ns           268 ns     138 ns     161 ns                   1.93                   1.66       0.86
         32 x 32     912 ns           908 ns     413 ns     458 ns                   2.20                   1.99       0.90
         64 x 64    2.87 us          2.88 us    1.35 us    1.29 us                   2.13                   2.24       1.05
       128 x 128     9.1 us          9.03 us    4.35 us    4.12 us                   2.08                   2.19       1.05
       256 x 256      25 us          25.3 us    13.7 us    11.8 us                   1.85                   2.15       1.16
       512 x 512    82.6 us          83.7 us    36.9 us    28.7 us                   2.27                   2.92       1.29
     1024 x 1024     237 us           235 us    63.6 us    81.5 us                   3.69                   2.88       0.78
     2048 x 2048     509 us           510 us     140 us     221 us                   3.64                   2.31       0.63
     4096 x 4096     450 us           457 us     188 us     453 us                   2.43                   1.01       0.42
   16384 x 16384    1.23 ms           1.2 ms     436 us    2.28 ms                   2.76                   0.53       0.19
   65536 x 65536    4.92 ms           4.7 ms    1.96 ms    13.1 ms                   2.39                   0.36       0.15
 262144 x 262144    21.7 ms          21.9 ms    8.45 ms    69.7 ms                   2.59                   0.31       0.12
     1200 x 1200     300 us           287 us    75.8 us    97.4 us                   3.79                   2.95       0.78
     2500 x 2500     995 us           956 us     114 us     282 us                   8.37                   3.39       0.40
       1024 x 16    18.1 us          17.9 us    9.28 us    9.48 us                   1.93                   1.89       0.98
      4096 x 256     419 us           411 us     120 us     162 us                   3.44                   2.53       0.74
    65536 x 2048    5.11 ms           4.5 ms    1.24 ms    4.88 ms                   3.62                   0.92       0.25
 100000 x 100000    10.6 ms          9.98 ms    5.46 ms    21.3 ms                   1.83                   0.47       0.26

sqr (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1    10.6 ns          10.4 ns     7.2 ns    24.6 ns                   1.44                   0.42       0.29
               2    15.2 ns          15.4 ns    10.2 ns    31.3 ns                   1.51                   0.49       0.33
               4    39.9 ns          44.1 ns      39 ns    37.1 ns                   1.13                   1.19       1.05
               8    80.5 ns          82.6 ns    62.7 ns    59.6 ns                   1.32                   1.39       1.05
              16     192 ns           195 ns     138 ns     122 ns                   1.41                   1.60       1.13
              32     601 ns           597 ns     369 ns     300 ns                   1.62                   1.99       1.23
              64    1.89 us          1.87 us     1.2 us     902 ns                   1.55                   2.07       1.33
             128    6.01 us          5.94 us    3.78 us    2.93 us                   1.57                   2.03       1.29
             256    19.8 us          19.7 us    11.4 us    8.21 us                   1.74                   2.40       1.38
             512    60.6 us          60.3 us    23.1 us    21.5 us                   2.61                   2.80       1.07
            1024     169 us           167 us    49.5 us    58.5 us                   3.37                   2.85       0.85
            2048     360 us           352 us    77.7 us     159 us                   4.52                   2.21       0.49
            4096     420 us           378 us     152 us     297 us                   2.50                   1.27       0.51
           16384     1.4 ms           999 us     444 us    1.62 ms                   2.25                   0.62       0.27
           65536    3.74 ms          3.45 ms    1.73 ms    7.67 ms                   2.00                   0.45       0.23
          262144    15.3 ms          14.9 ms    10.2 ms    43.2 ms                   1.46                   0.34       0.24

div (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           2 x 1    64.6 ns          67.4 ns    16.2 ns    50.6 ns                   4.16                   1.33       0.32
           4 x 2     147 ns           145 ns    53.6 ns    67.5 ns                   2.70                   2.14       0.79
           8 x 4     179 ns           179 ns     106 ns     110 ns                   1.69                   1.63       0.96
          16 x 8     289 ns           293 ns     208 ns     185 ns                   1.41                   1.58       1.12
         32 x 16     622 ns           602 ns     427 ns     347 ns                   1.41                   1.73       1.23
         64 x 32    1.86 us           1.8 us    1.06 us     926 ns                   1.70                   1.94       1.14
        128 x 64    5.81 us          5.61 us    3.25 us    2.83 us                   1.72                   1.99       1.15
       256 x 128    17.3 us            17 us    9.02 us    7.98 us                   1.89                   2.13       1.13
       512 x 256    54.4 us          53.4 us      27 us    24.9 us                   1.98                   2.15       1.09
      1024 x 512     158 us           155 us    82.2 us      73 us                   1.89                   2.13       1.13
     2048 x 1024     494 us           484 us     218 us     197 us                   2.23                   2.46       1.11
     4096 x 2048    1.48 ms          1.46 ms     483 us     505 us                   3.03                   2.90       0.96
     8192 x 4096       4 ms          3.92 ms     930 us    1.23 ms                   4.21                   3.19       0.76
   32768 x 16384      20 ms          19.1 ms     3.5 ms    6.68 ms                   5.47                   2.87       0.52
  131072 x 65536    91.6 ms          96.2 ms    14.3 ms    32.6 ms                   6.71                   2.95       0.44
        1024 x 1    4.42 us          5.16 us    5.12 us    3.41 us                   1.01                   1.51       1.50
     1024 x 1000    35.3 us          34.3 us    15.5 us    11.7 us                   2.21                   2.94       1.33
     16384 x 256    3.42 ms          3.36 ms    1.69 ms    1.14 ms                   1.99                   2.93       1.48

print (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1     259 ns           258 ns    14.2 ns    65.1 ns                  18.23                   3.96       0.22
               4     634 ns           629 ns     162 ns     163 ns                   3.89                   3.85       0.99
              16    1.82 us          1.84 us     689 ns     863 ns                   2.67                   2.13       0.80
              64    9.64 us          9.57 us    2.92 us    4.52 us                   3.28                   2.12       0.64
             256    71.1 us          69.5 us    27.3 us    28.5 us                   2.55                   2.44       0.96
            1024     643 us           617 us     273 us     219 us                   2.26                   2.82       1.25
            4096    5.47 ms          5.36 ms    1.56 ms    1.77 ms                   3.43                   3.03       0.88
           16384    39.4 ms          37.7 ms    3.94 ms      12 ms                   9.58                   3.14       0.33

parse (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1     121 ns           121 ns    54.3 ns    60.3 ns                   2.22                   2.00       0.90
               4     350 ns           326 ns     123 ns     141 ns                   2.66                   2.31       0.87
              16     984 ns           866 ns     491 ns     450 ns                   1.76                   1.93       1.09
              64    5.38 us             5 us    3.55 us    2.12 us                   1.41                   2.35       1.67
             256    42.5 us          40.7 us    21.5 us    14.9 us                   1.89                   2.74       1.45
            1024     363 us           363 us     168 us     107 us                   2.16                   3.39       1.57
            4096    2.82 ms          2.79 ms     936 us     779 us                   2.98                   3.58       1.20
           16384    13.5 ms          12.7 ms    2.58 ms    5.27 ms                   4.92                   2.41       0.49

gcd (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1     452 ns           424 ns     427 ns     107 ns                   0.99                   3.95       3.98
           4 x 4    1.71 us          1.62 us     1.9 us     931 ns                   0.85                   1.74       2.05
         16 x 16    12.4 us          11.6 us    12.7 us    4.06 us                   0.91                   2.85       3.14
         64 x 64    80.9 us          77.5 us    79.4 us    20.1 us                   0.98                   3.85       3.94
       256 x 256     838 us           822 us     584 us     164 us                   1.41                   5.01       3.56
     1024 x 1024    6.92 ms          6.68 ms    5.49 ms    1.43 ms                   1.22                   4.67       3.84
     4096 x 4096    53.2 ms          52.4 ms    27.3 ms    11.1 ms                   1.92                   4.72       2.46
   16384 x 16384     298 ms           296 ms     119 ms    69.8 ms                   2.48                   4.23       1.71

factorial (n)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
              20     364 ns           374 ns    1.29 ns    26.1 ns                 289.97                  14.36       0.05
             100    1.42 us          1.43 us     348 ns     119 ns                   4.11                  11.97       2.91
            1000    19.2 us            19 us    5.95 us    2.94 us                   3.19                   6.45       2.02
           10000     649 us           659 us     191 us     149 us                   3.45                   4.41       1.28
          100000    16.2 ms          16.2 ms    2.68 ms    4.71 ms                   6.02                   3.43       0.57
```

## On x86-64

These are from GitHub's shared runners, so the ratios say more than the times. They are still not times of Rattle.

Products, squares and quotients, on an AMD EPYC 9V74. The port is built for `x86-64-v3`, which has AVX2 and BMI2, and runs its portable loops. The C++ library is built by GCC for the CPU. GNU MP is Ubuntu's package.

```
x86_64 Linux, one thread, median of 3 rounds, all results equal. A ratio above 1 is slower.

mul (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1      34 ns          31.6 ns    20.2 ns    21.1 ns                   1.56                   1.50       0.96
           2 x 2    33.1 ns          32.1 ns    20.5 ns    20.8 ns                   1.57                   1.54       0.99
           4 x 4    39.4 ns          38.5 ns    44.1 ns    25.2 ns                   0.87                   1.53       1.75
           8 x 8    83.1 ns          75.2 ns     109 ns    52.1 ns                   0.69                   1.44       2.09
         16 x 16     216 ns           215 ns     381 ns     168 ns                   0.56                   1.28       2.27
         32 x 32     718 ns           748 ns    1.22 us     519 ns                   0.62                   1.44       2.34
         64 x 64    2.18 us          2.17 us    3.92 us    1.59 us                   0.55                   1.37       2.47
       128 x 128     6.7 us          6.75 us    12.2 us     5.1 us                   0.55                   1.32       2.40
       256 x 256    20.3 us          20.4 us    36.8 us    13.7 us                   0.55                   1.48       2.68
       512 x 512    58.5 us          58.7 us     101 us    36.7 us                   0.58                   1.60       2.76
     1024 x 1024     167 us           167 us     307 us     101 us                   0.54                   1.66       3.04
     2048 x 2048     686 us           684 us     838 us     258 us                   0.82                   2.65       3.25
     4096 x 4096    1.48 ms           1.5 ms    2.57 ms     670 us                   0.58                   2.24       3.84
     1200 x 1200     210 us           211 us     378 us     133 us                   0.56                   1.58       2.83
     2500 x 2500    1.17 ms          1.16 ms    1.13 ms     353 us                   1.02                   3.28       3.21
       1024 x 16    16.3 us          16.3 us      20 us    10.9 us                   0.81                   1.50       1.84
      4096 x 256     333 us           333 us     594 us     194 us                   0.56                   1.72       3.07

sqr (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1    33.5 ns          34.2 ns    17.9 ns    18.6 ns                   1.91                   1.84       0.96
               2    31.7 ns          33.5 ns    20.9 ns    18.6 ns                   1.60                   1.80       1.13
               4    40.3 ns          39.1 ns    36.4 ns    20.7 ns                   1.08                   1.89       1.76
               8    80.8 ns          69.1 ns    83.6 ns    42.5 ns                   0.83                   1.63       1.97
              16     177 ns           175 ns     233 ns     108 ns                   0.75                   1.61       2.15
              32     630 ns           630 ns     806 ns     366 ns                   0.78                   1.72       2.20
              64     1.8 us          1.79 us    2.58 us    1.13 us                   0.70                   1.58       2.28
             128    5.48 us          5.42 us    8.19 us    3.17 us                   0.66                   1.71       2.58
             256    16.3 us          16.2 us    24.7 us    9.27 us                   0.65                   1.74       2.67
             512    49.4 us          49.3 us     102 us      27 us                   0.48                   1.82       3.76
            1024     137 us           137 us     298 us    66.7 us                   0.46                   2.05       4.47
            2048     433 us           433 us     844 us     180 us                   0.51                   2.41       4.69
            4096    1.03 ms          1.04 ms    1.84 ms     491 us                   0.56                   2.11       3.75

div (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           2 x 1      44 ns          45.4 ns    31.9 ns    37.2 ns                   1.42                   1.22       0.86
           4 x 2     104 ns           105 ns    63.3 ns      49 ns                   1.66                   2.14       1.29
           8 x 4     132 ns           130 ns     102 ns    83.6 ns                   1.28                   1.56       1.22
          16 x 8     244 ns           235 ns     201 ns     154 ns                   1.17                   1.52       1.30
         32 x 16     551 ns           503 ns     577 ns     319 ns                   0.87                   1.58       1.81
         64 x 32    1.56 us          1.45 us    1.79 us    1.02 us                   0.81                   1.41       1.75
        128 x 64    4.57 us          4.29 us    6.76 us    3.18 us                   0.63                   1.35       2.13
       256 x 128    13.4 us          12.9 us    19.9 us    9.34 us                   0.65                   1.38       2.13
       512 x 256    40.8 us          39.9 us    64.9 us    29.5 us                   0.62                   1.35       2.20
      1024 x 512     123 us           121 us     204 us    85.8 us                   0.59                   1.41       2.38
     2048 x 1024     369 us           363 us     620 us     250 us                   0.59                   1.45       2.48
     4096 x 2048    1.09 ms          1.07 ms    3.99 ms     697 us                   0.27                   1.54       5.72
        1024 x 1     3.9 us          4.65 us     4.9 us     3.4 us                   0.95                   1.37       1.44
     1024 x 1000    29.4 us          26.1 us    35.7 us    16.4 us                   0.73                   1.59       2.17
```

Without AVX2 and BMI2, the port takes about a tenth longer at 2048 x 2048 and a sixth longer at 1024 x 1024.

The machine code of the kernels, on an Intel Xeon Platinum 8573C. `tools/kernels.py` takes it from `limbs/specs/Code.antt` and has the system's assembler encode it. `loop` is a plain loop on 128-bit integers. Times are nanoseconds for one call, the best of 12 runs.

```
kernel      limbs      code      loop       C++       GMP  code / C++  code / GMP
add_n           1      3.01      2.26      3.69      5.02        0.82        0.60
add_n           4      3.80      5.13      5.20      4.78        0.73        0.80
add_n           7      4.70      7.08      7.40      6.70        0.63        0.70
add_n          16      7.72     13.01     13.08      6.38        0.59        1.21
add_n          64     23.47     45.26     45.29     18.45        0.52        1.27
add_n         256     88.19    177.26    174.09     82.32        0.51        1.07
add_n        1024    354.98    697.35    689.55    339.19        0.51        1.05
sub_n           1      3.33      2.54      3.83      4.70        0.87        0.71
sub_n           4      3.68      5.89      5.24      5.36        0.70        0.69
sub_n           7      4.70      7.71      7.21      6.68        0.65        0.70
sub_n          16      7.63     12.56     13.08      7.56        0.58        1.01
sub_n          64     23.80     50.03     45.28     18.53        0.53        1.28
sub_n         256     88.18    246.62    174.15     79.65        0.51        1.11
sub_n        1024    357.57   1011.14    689.58    335.65        0.52        1.07
add_same        1      2.76      2.69      3.83      5.03        0.72        0.55
add_same        4      3.68      4.51      5.23      4.88        0.70        0.75
add_same        7      4.37      6.09      7.06      6.39        0.62        0.68
add_same       16      7.46     12.13     13.08      6.37        0.57        1.17
add_same       64     23.46     45.04     45.30     18.51        0.52        1.27
add_same      256     87.59    182.52    174.16     82.68        0.50        1.06
add_same     1024    354.77    698.01    689.44    344.56        0.51        1.03
sub_same        1      3.35      2.74      3.60      4.70        0.93        0.71
sub_same        4      3.69      4.89      5.24      4.89        0.71        0.76
sub_same        7      4.36      6.70      7.07      6.06        0.62        0.72
sub_same       16      7.38     12.73     13.08      7.67        0.56        0.96
sub_same       64     23.46     50.08     45.31     18.66        0.52        1.26
sub_same      256     87.84    246.06    174.17     82.72        0.50        1.06
sub_same     1024    358.01   1019.54    689.28    345.72        0.52        1.04
mul_1           1      3.35      2.68      4.03      4.83        0.83        0.69
mul_1           4      3.69      5.17      6.44      6.19        0.57        0.60
mul_1           7      5.37      7.34      8.40      6.10        0.64        0.88
mul_1          16      7.72     13.07     16.46     10.58        0.47        0.73
mul_1          64     23.80     45.26     56.80     42.57        0.42        0.56
mul_1         256     88.18    184.86    217.70    189.70        0.41        0.46
mul_1        1024    357.98    724.77    861.14    811.29        0.42        0.44
addmul_1        1      3.50      2.76      4.32      4.43        0.81        0.79
addmul_1        4      4.70      6.03      7.72      5.18        0.61        0.91
addmul_1        7      6.72      7.78     11.07      6.72        0.61        1.00
addmul_1       16     11.73     15.45     20.14     11.95        0.58        0.98
addmul_1       64     39.92     62.25     72.50     45.58        0.55        0.88
addmul_1      256    156.12    284.97    281.96    191.32        0.55        0.82
addmul_1     1024    620.79   1156.05   1120.39    781.65        0.55        0.79
submul_1        1      3.23      3.02      4.08      4.50        0.79        0.72
submul_1        4      4.70      6.37      7.94      5.88        0.59        0.80
submul_1        7      6.70      8.39     11.40      6.37        0.59        1.05
submul_1       16     10.73     15.58     21.79     11.83        0.49        0.91
submul_1       64     41.16     69.07     78.16     45.57        0.53        0.90
submul_1      256    173.73    301.42    303.52    191.41        0.57        0.91
submul_1     1024    716.62   1210.32   1214.90    782.12        0.59        0.92
```
