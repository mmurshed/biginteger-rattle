#!/usr/bin/env python3
"""Adds division probes to bench/src/main.rs and //div to its deps, for sweeps in a variant tree.
  dauto/drec/dnew  one call of div::divrem_by with Auto, Recursive, Newton (n = dividend, m = divisor)
  dkept            Divider::new then divrem, both timed (one-shot with reciprocal construction)
  dreuse           Divider::divrem only, with the Divider built outside the timing
"""
import pathlib, sys
root = pathlib.Path(sys.argv[1])
main = root / "bench" / "src" / "main.rs"
s = main.read_text()
arms = '''        "dauto" | "drec" | "dnew" | "dkept" | "dreuse" => {
            let (a, b) = (random.number(n), random.number(m));
            let algorithm = match operation {
                "drec" => div::Algorithm::Recursive,
                "dnew" => div::Algorithm::Newton,
                _ => div::Algorithm::Auto,
            };
            match operation {
                "dkept" => (time(ms, || { let d = div::Divider::new(bb(&b).limbs()); d.divrem(bb(&a).limbs()) }), hash_limbs(&BigInt::zero())),
                "dreuse" => {
                    let d = div::Divider::new(b.limbs());
                    (time(ms, || d.divrem(a.limbs())), hash_limbs(&BigInt::zero()))
                }
                _ => {
                    let (q, r) = div::divrem_by(algorithm, a.limbs(), b.limbs());
                    (time(ms, || div::divrem_by(algorithm, bb(&a).limbs(), bb(&b).limbs())), hash_limbs(&BigInt::from_limbs(false, q)) ^ r.len() as u64)
                }
            }
        }
'''
anchor = '        "sqr" => {\n'
assert s.count(anchor) == 1
s = s.replace(anchor, arms + anchor)
main.write_text(s)
bazel = root / "bench" / "BUILD.bazel"
b = bazel.read_text()
b = b.replace('"//numtheory",', '"//numtheory",\n        "//div",', 1)
bazel.write_text(b)
print("probe patched", main)
