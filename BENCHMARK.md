# Times against the C++ library and GNU MP

`tools/bench.py` made these on an Apple M1 Max. **They are not times of Rattle.** The port was compiled by rustc from the same source, since the Rattle compiler needs x86-64 Linux. There, `bazel build //bench` and `tools/bench.py --rattle bazel-bin/bench/bench` time the real thing.

`port` has overflow checks on, as Rattle's Rust dialect has. `port, unchecked` has them off, as proved kernels would run. The C++ library is compiled for the CPU with `-O3`. GNU MP is Homebrew's, whose kernels are in assembly. All libraries compute on the same operands, and the script stops if any two results differ.

What to keep in mind:

- The C++ library draws on hand-tuned kernels for this CPU. The port has portable loops only.
- `xgcd` makes both coefficients in every library.
- With all cores, the port uses three threads, one for each prime, and starts them for each product. The C++ library keeps a pool. GNU MP has one thread.
- The C++ library answers small factorials, and prints one-limb numbers, by a shorter path that the port does not have.

## One thread

```
arm64 Darwin, one thread, median of 5 rounds, all results equal. A ratio above 1 is slower.

add (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    8.07 ns          8.09 ns    8.69 ns    26.3 ns                   0.93                   0.31       0.33
           4 x 4    33.2 ns          33.2 ns    32.5 ns    27.6 ns                   1.02                   1.20       1.18
         16 x 16    42.3 ns          42.5 ns      38 ns    29.2 ns                   1.12                   1.45       1.30
         64 x 64     108 ns           108 ns    67.5 ns    44.3 ns                   1.59                   2.43       1.52
     1024 x 1024    1.51 us          1.52 us     679 ns     342 ns                   2.23                   4.44       1.99
   16384 x 16384    25.1 us          25.2 us    10.1 us    5.31 us                   2.49                   4.74       1.91
 262144 x 262144     396 us           397 us     162 us    82.1 us                   2.45                   4.84       1.97

sub (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    9.31 ns          9.62 ns      18 ns      24 ns                   0.54                   0.40       0.75
           4 x 4    13.3 ns          13.7 ns    11.5 ns    28.1 ns                   1.19                   0.49       0.41
         16 x 16    44.7 ns          44.4 ns    39.2 ns    29.8 ns                   1.13                   1.49       1.32
         64 x 64    88.1 ns          88.2 ns      69 ns    45.9 ns                   1.28                   1.92       1.51
     1024 x 1024    1.08 us          1.08 us     680 ns     345 ns                   1.59                   3.12       1.97
   16384 x 16384    18.2 us          18.2 us    10.1 us    5.31 us                   1.81                   3.43       1.90
 262144 x 262144     303 us           301 us     159 us      82 us                   1.90                   3.68       1.93

mul (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1      10 ns          10.3 ns    8.07 ns    23.6 ns                   1.27                   0.43       0.34
           2 x 2    13.4 ns          13.4 ns    10.9 ns    30.2 ns                   1.23                   0.44       0.36
           4 x 4    50.6 ns          50.3 ns    39.2 ns    38.4 ns                   1.28                   1.31       1.02
           8 x 8     101 ns          99.4 ns    72.9 ns    72.4 ns                   1.36                   1.37       1.01
         16 x 16     263 ns           262 ns     134 ns     154 ns                   1.95                   1.69       0.87
         32 x 32     881 ns           875 ns     399 ns     439 ns                   2.19                   1.99       0.91
         64 x 64    2.78 us          2.78 us    1.31 us    1.25 us                   2.12                   2.22       1.05
       128 x 128    8.83 us           8.8 us    4.16 us    3.95 us                   2.12                   2.23       1.05
       256 x 256    24.2 us          24.2 us    13.1 us    11.1 us                   1.85                   2.17       1.17
       512 x 512    80.3 us          80.3 us    39.1 us    27.4 us                   2.05                   2.93       1.43
     1024 x 1024     230 us           230 us    83.2 us    79.3 us                   2.77                   2.91       1.05
     2048 x 2048     498 us           498 us     178 us     213 us                   2.79                   2.34       0.84
     4096 x 4096    1.05 ms          1.05 ms     389 us     433 us                   2.70                   2.43       0.90
   16384 x 16384    4.76 ms          4.75 ms    1.83 ms    2.19 ms                   2.59                   2.16       0.84
   65536 x 65536    25.5 ms          25.2 ms    8.49 ms    12.2 ms                   2.96                   2.06       0.69
 262144 x 262144     111 ms           110 ms      51 ms    65.1 ms                   2.15                   1.68       0.78
     1200 x 1200     285 us           277 us     112 us    94.6 us                   2.47                   2.93       1.18
     2500 x 2500     940 us           934 us     241 us     269 us                   3.87                   3.46       0.89
       1024 x 16    17.5 us          17.5 us    8.97 us    9.04 us                   1.95                   1.93       0.99
      4096 x 256     400 us           401 us     205 us     158 us                   1.95                   2.53       1.30
    65536 x 2048      18 ms          17.8 ms    4.41 ms    4.74 ms                   4.04                   3.76       0.93

sqr (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1    10.2 ns          10.2 ns    7.14 ns    23.6 ns                   1.43                   0.43       0.30
               2    14.7 ns          15.8 ns    9.62 ns    29.9 ns                   1.65                   0.53       0.32
               4    38.7 ns          39.3 ns    41.5 ns    35.6 ns                   0.95                   1.10       1.16
               8    78.8 ns            79 ns    66.8 ns      57 ns                   1.18                   1.39       1.17
              16     186 ns           188 ns     133 ns     117 ns                   1.41                   1.60       1.13
              32     575 ns           574 ns     356 ns     290 ns                   1.61                   1.98       1.23
              64     1.8 us          1.79 us    1.16 us     858 ns                   1.54                   2.09       1.35
             128    5.73 us          5.73 us    3.66 us    2.79 us                   1.57                   2.06       1.31
             256      19 us            19 us    11.1 us    7.92 us                   1.71                   2.40       1.40
             512    58.7 us          58.8 us    28.7 us    20.7 us                   2.04                   2.84       1.39
            1024     163 us           163 us    59.7 us    56.3 us                   2.74                   2.90       1.06
            2048     346 us           344 us     129 us     154 us                   2.67                   2.24       0.84
            4096     723 us           723 us     278 us     283 us                   2.60                   2.55       0.98
           16384    3.29 ms          3.29 ms     1.3 ms    1.53 ms                   2.53                   2.14       0.85
           65536    17.3 ms          17.1 ms    5.94 ms    7.39 ms                   2.88                   2.32       0.80
          262144    75.1 ms          74.6 ms    47.2 ms      41 ms                   1.58                   1.82       1.15

div (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           2 x 1    64.5 ns          65.2 ns    15.6 ns    48.1 ns                   4.18                   1.36       0.32
           4 x 2     141 ns           137 ns    50.3 ns      65 ns                   2.72                   2.11       0.77
           8 x 4     175 ns           171 ns    99.4 ns     105 ns                   1.72                   1.62       0.94
          16 x 8     280 ns           282 ns     199 ns     176 ns                   1.42                   1.61       1.13
         32 x 16     594 ns           579 ns     410 ns     336 ns                   1.41                   1.72       1.22
         64 x 32     1.8 us          1.74 us    1.01 us     892 ns                   1.72                   1.95       1.13
        128 x 64    5.56 us          5.43 us    3.13 us     2.7 us                   1.74                   2.01       1.16
       256 x 128    16.7 us          16.5 us    8.71 us    7.69 us                   1.89                   2.14       1.13
       512 x 256    52.7 us          52.1 us    25.7 us    23.5 us                   2.02                   2.21       1.09
      1024 x 512     153 us           152 us      78 us    69.8 us                   1.94                   2.17       1.12
     2048 x 1024     475 us           473 us     237 us     190 us                   1.99                   2.50       1.25
     4096 x 2048    1.42 ms          1.41 ms    1.05 ms     482 us                   1.35                   2.92       2.17
     8192 x 4096    3.85 ms          3.85 ms    2.29 ms    1.16 ms                   1.68                   3.32       1.98
   32768 x 16384    24.2 ms          24.2 ms      11 ms    6.17 ms                   2.20                   3.92       1.78
  131072 x 65536     137 ms           137 ms    61.1 ms    31.4 ms                   2.24                   4.35       1.95
        1024 x 1     4.3 us          4.93 us    4.91 us    3.23 us                   1.01                   1.53       1.52
     1024 x 1000    34.3 us          33.1 us    14.9 us    11.2 us                   2.22                   2.97       1.34
     16384 x 256    3.29 ms          3.25 ms    1.63 ms    1.09 ms                   2.00                   2.98       1.49

divexact (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           4 x 2     117 ns           108 ns    49.1 ns    42.9 ns                   2.21                   2.52       1.14
          16 x 8     124 ns           123 ns     174 ns    70.7 ns                   0.71                   1.74       2.46
         64 x 32     685 ns           673 ns     368 ns     296 ns                   1.83                   2.27       1.24
       256 x 128    10.9 us          10.7 us    4.97 us    3.86 us                   2.14                   2.76       1.29
      1024 x 512     167 us           167 us    74.3 us    44.3 us                   2.25                   3.77       1.68
     4096 x 2048    1.53 ms          1.53 ms     564 us     369 us                   2.71                   4.14       1.53
   32768 x 16384    18.5 ms          18.2 ms     5.9 ms    4.99 ms                   3.09                   3.66       1.18

gcd (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1     432 ns           414 ns     412 ns     101 ns                   1.00                   4.08       4.07
           4 x 4    1.64 us          1.54 us    1.81 us     897 ns                   0.85                   1.71       2.02
         16 x 16    11.9 us          11.5 us    12.4 us    3.84 us                   0.93                   3.00       3.23
         64 x 64    76.5 us          74.1 us    75.5 us    18.8 us                   0.98                   3.95       4.02
       256 x 256     806 us           792 us     565 us     159 us                   1.40                   4.99       3.56
     1024 x 1024    6.54 ms          6.46 ms    5.31 ms    1.36 ms                   1.22                   4.74       3.90
     4096 x 4096    50.8 ms          50.3 ms    27.3 ms    10.4 ms                   1.84                   4.84       2.63
   16384 x 16384     348 ms           344 ms     155 ms      66 ms                   2.22                   5.21       2.34

xgcd (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    1.24 us           1.2 us    2.39 us     223 ns                   0.50                   5.38      10.72
           4 x 4    2.81 us          2.73 us    4.19 us    1.01 us                   0.65                   2.69       4.13
         16 x 16    21.3 us          20.9 us    29.1 us    4.05 us                   0.72                   5.16       7.20
         64 x 64     135 us           132 us     169 us      22 us                   0.78                   5.99       7.69
       256 x 256    1.16 ms          1.14 ms     1.2 ms     210 us                   0.95                   5.42       5.70
     1024 x 1024    8.57 ms          8.44 ms    7.74 ms     1.7 ms                   1.09                   4.96       4.55

powmod (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    3.91 us          3.92 us       1 us     342 ns                   3.90                  11.45       2.93
           4 x 4    35.7 us          35.2 us    19.8 us    14.2 us                   1.77                   2.48       1.40
           8 x 8     132 us           133 us    72.7 us    47.5 us                   1.83                   2.80       1.53
         16 x 16     585 us           570 us     334 us     258 us                   1.71                   2.21       1.29
         32 x 32     4.4 ms          4.39 ms    2.82 ms    1.74 ms                   1.56                   2.53       1.62
         64 x 64    30.8 ms          30.7 ms    17.8 ms    12.6 ms                   1.72                   2.44       1.42

sqrt (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               2     179 ns           159 ns    40.3 ns      46 ns                   3.95                   3.46       0.88
               4     560 ns           543 ns     171 ns    84.2 ns                   3.18                   6.45       2.03
              16    1.67 us          1.66 us     938 ns     214 ns                   1.77                   7.76       4.39
              64    3.58 us          3.57 us    2.46 us     766 ns                   1.45                   4.66       3.21
             256    15.6 us          15.3 us    9.84 us    5.64 us                   1.55                   2.71       1.74
            1024     115 us           114 us    63.3 us    49.1 us                   1.80                   2.33       1.29
            4096     995 us           993 us     486 us     399 us                   2.04                   2.48       1.22
           16384    7.39 ms          7.41 ms    3.91 ms    2.55 ms                   1.89                   2.91       1.54

print (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1     248 ns           247 ns    13.7 ns    61.9 ns                  18.04                   3.99       0.22
               4     612 ns           614 ns     155 ns     156 ns                   3.96                   3.95       1.00
              16    1.73 us           1.8 us     659 ns     811 ns                   2.73                   2.22       0.81
              64    9.24 us          9.33 us     2.8 us    4.27 us                   3.34                   2.19       0.66
             256    68.2 us          67.8 us    26.7 us    27.5 us                   2.54                   2.47       0.97
            1024     600 us           594 us     239 us     211 us                   2.48                   2.82       1.14
            4096    5.22 ms          5.17 ms    2.02 ms    1.65 ms                   2.56                   3.13       1.22
           16384    39.1 ms          38.9 ms    13.1 ms    11.3 ms                   2.96                   3.43       1.16

parse (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1     123 ns           113 ns    52.6 ns    56.9 ns                   2.14                   1.98       0.92
               4     349 ns           310 ns     115 ns     131 ns                   2.70                   2.36       0.87
              16     944 ns           857 ns     474 ns     419 ns                   1.81                   2.04       1.13
              64    5.17 us          4.75 us    3.36 us       2 us                   1.41                   2.37       1.68
             256    40.7 us            39 us    20.5 us      14 us                   1.91                   2.78       1.46
            1024     354 us           346 us     149 us     102 us                   2.33                   3.39       1.46
            4096    2.73 ms           2.7 ms     977 us     754 us                   2.77                   3.58       1.30
           16384    16.6 ms          16.4 ms    5.62 ms    4.88 ms                   2.92                   3.37       1.15

factorial (n)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
              20     361 ns           364 ns    1.24 ns    24.9 ns                 293.24                  14.59       0.05
             100     1.4 us          1.39 us     325 ns     115 ns                   4.27                  12.13       2.84
            1000    18.8 us          18.5 us    5.57 us    2.82 us                   3.32                   6.57       1.98
           10000     635 us           637 us     203 us     142 us                   3.13                   4.48       1.43
          100000    22.3 ms            22 ms    4.56 ms    4.52 ms                   4.82                   4.86       1.01

binomial (n, k)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
        100 x 50     928 ns           915 ns     377 ns    72.4 ns                   2.43                  12.64       5.21
      1000 x 500    6.42 us          6.38 us    2.17 us    1.41 us                   2.94                   4.54       1.55
    10000 x 5000    64.6 us          64.8 us    25.8 us    10.8 us                   2.52                   5.98       2.38
  100000 x 50000     973 us           960 us     492 us     290 us                   1.95                   3.31       1.70
```

## All cores

```
arm64 Darwin, all threads, median of 5 rounds, all results equal. A ratio above 1 is slower.

mul (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           1 x 1    9.99 ns          10.3 ns    7.76 ns    26.9 ns                   1.32                   0.38       0.29
           2 x 2    13.4 ns          13.4 ns    10.9 ns    30.2 ns                   1.23                   0.44       0.36
           4 x 4    50.5 ns          50.3 ns    39.3 ns      39 ns                   1.28                   1.29       1.01
           8 x 8     100 ns          99.5 ns      73 ns    72.4 ns                   1.36                   1.37       1.01
         16 x 16     263 ns           262 ns     134 ns     156 ns                   1.95                   1.68       0.86
         32 x 32     880 ns           875 ns     399 ns     440 ns                   2.19                   1.99       0.91
         64 x 64    2.78 us          2.76 us    1.31 us    1.25 us                   2.11                   2.21       1.05
       128 x 128    8.83 us           8.8 us    4.15 us    3.94 us                   2.12                   2.23       1.05
       256 x 256    24.2 us          24.2 us    13.1 us    11.1 us                   1.85                   2.18       1.18
       512 x 512      80 us            80 us    21.3 us    27.4 us                   3.75                   2.92       0.78
     1024 x 1024     230 us           230 us    41.8 us    79.3 us                   5.51                   2.90       0.53
     2048 x 2048     268 us           267 us    70.9 us     213 us                   3.76                   1.25       0.33
     4096 x 4096     480 us           478 us     132 us     432 us                   3.62                   1.10       0.31
   16384 x 16384    1.92 ms          1.91 ms     412 us     2.2 ms                   4.63                   0.87       0.19
   65536 x 65536    9.57 ms          9.47 ms    1.74 ms    12.2 ms                   5.43                   0.78       0.14
 262144 x 262144    42.2 ms          41.9 ms    6.54 ms      65 ms                   6.40                   0.64       0.10
     1200 x 1200     285 us           277 us    56.9 us    94.4 us                   4.88                   2.94       0.60
     2500 x 2500     431 us           426 us     104 us     270 us                   4.09                   1.58       0.39
       1024 x 16    17.5 us          17.5 us    9.03 us    9.04 us                   1.93                   1.93       1.00
      4096 x 256     401 us           400 us    92.1 us     158 us                   4.35                   2.53       0.58
    65536 x 2048    6.98 ms          6.92 ms       1 ms    4.74 ms                   6.89                   1.46       0.21

sqr (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
               1    10.2 ns          10.3 ns    6.96 ns    23.6 ns                   1.48                   0.43       0.29
               2    14.7 ns          15.8 ns    9.78 ns    29.9 ns                   1.62                   0.53       0.33
               4    40.5 ns          39.2 ns    37.1 ns    35.6 ns                   1.06                   1.10       1.04
               8    78.8 ns          79.2 ns    60.1 ns    57.2 ns                   1.32                   1.39       1.05
              16     186 ns           188 ns     133 ns     117 ns                   1.42                   1.61       1.13
              32     576 ns           575 ns     355 ns     289 ns                   1.62                   1.99       1.23
              64     1.8 us          1.79 us    1.16 us     856 ns                   1.54                   2.09       1.36
             128    5.73 us          5.73 us    3.67 us    2.78 us                   1.56                   2.06       1.32
             256      19 us            19 us    11.1 us     7.9 us                   1.72                   2.41       1.40
             512    58.7 us          58.6 us    21.4 us    20.7 us                   2.74                   2.84       1.04
            1024     163 us           163 us    44.4 us    56.4 us                   3.68                   2.90       0.79
            2048     214 us           212 us    75.3 us     153 us                   2.82                   1.39       0.49
            4096     365 us           362 us     129 us     283 us                   2.80                   1.28       0.46
           16384    1.39 ms          1.38 ms     410 us    1.53 ms                   3.38                   0.90       0.27
           65536    6.71 ms          6.65 ms     1.6 ms     7.4 ms                   4.15                   0.90       0.22
          262144    29.3 ms          29.2 ms    6.51 ms    40.5 ms                   4.49                   0.72       0.16

div (limbs)
                       port  port, unchecked        C++        GMP  port, unchecked / C++  port, unchecked / GMP  C++ / GMP
           2 x 1    64.3 ns          65.2 ns    15.9 ns    48.1 ns                   4.11                   1.36       0.33
           4 x 2     140 ns           136 ns    50.5 ns      65 ns                   2.70                   2.10       0.78
           8 x 4     172 ns           171 ns     100 ns     105 ns                   1.71                   1.62       0.95
          16 x 8     281 ns           282 ns     199 ns     175 ns                   1.42                   1.61       1.13
         32 x 16     594 ns           581 ns     410 ns     332 ns                   1.42                   1.75       1.23
         64 x 32     1.8 us          1.74 us    1.01 us     892 ns                   1.72                   1.95       1.13
        128 x 64    5.57 us          5.44 us    3.13 us    2.69 us                   1.74                   2.02       1.16
       256 x 128    16.7 us          16.5 us    8.71 us    7.69 us                   1.90                   2.15       1.13
       512 x 256    52.9 us          52.2 us    25.8 us    23.6 us                   2.03                   2.21       1.09
      1024 x 512     153 us           152 us    77.9 us    69.9 us                   1.95                   2.17       1.12
     2048 x 1024     476 us           473 us     214 us     190 us                   2.21                   2.50       1.13
     4096 x 2048    1.42 ms          1.41 ms     457 us     482 us                   3.09                   2.92       0.95
     8192 x 4096    3.42 ms           3.4 ms     886 us    1.16 ms                   3.84                   2.93       0.76
   32768 x 16384    17.5 ms          17.5 ms    2.97 ms    6.17 ms                   5.90                   2.83       0.48
  131072 x 65536    86.2 ms            86 ms    13.7 ms    31.3 ms                   6.28                   2.75       0.44
        1024 x 1     4.3 us          4.93 us    4.92 us    3.22 us                   1.00                   1.53       1.53
     1024 x 1000    34.3 us          33.2 us    14.9 us    11.1 us                   2.22                   2.98       1.34
     16384 x 256    3.29 ms          3.26 ms    1.63 ms    1.09 ms                   2.00                   2.99       1.49
```
