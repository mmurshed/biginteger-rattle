#!/usr/bin/env python3
"""Adds a counting global allocator and a count mode to bench/src/main.rs of a variant tree.
With MILLISECONDS 0 the operation runs once after one warm-up call, and the requests and bytes of that
single call go to stderr as `COUNT op n m requests bytes`. Used only on variant trees, never the repo."""
import pathlib, sys
root = pathlib.Path(sys.argv[1])
path = root / "bench" / "src" / "main.rs"
s = path.read_text()
alloc = '''
use std::alloc::{GlobalAlloc, Layout, System};
use std::sync::atomic::{AtomicU64, Ordering as AtomicOrdering};
static REQUESTS: AtomicU64 = AtomicU64::new(0);
static BYTES: AtomicU64 = AtomicU64::new(0);
struct Counting;
#[allow(unsafe_op_in_unsafe_fn)]
unsafe impl GlobalAlloc for Counting {
    unsafe fn alloc(&self, layout: Layout) -> *mut u8 {
        REQUESTS.fetch_add(1, AtomicOrdering::Relaxed);
        BYTES.fetch_add(layout.size() as u64, AtomicOrdering::Relaxed);
        System.alloc(layout)
    }
    unsafe fn alloc_zeroed(&self, layout: Layout) -> *mut u8 {
        REQUESTS.fetch_add(1, AtomicOrdering::Relaxed);
        BYTES.fetch_add(layout.size() as u64, AtomicOrdering::Relaxed);
        System.alloc_zeroed(layout)
    }
    unsafe fn realloc(&self, ptr: *mut u8, layout: Layout, new_size: usize) -> *mut u8 {
        REQUESTS.fetch_add(1, AtomicOrdering::Relaxed);
        BYTES.fetch_add(new_size as u64, AtomicOrdering::Relaxed);
        System.realloc(ptr, layout, new_size)
    }
    unsafe fn dealloc(&self, ptr: *mut u8, layout: Layout) {
        System.dealloc(ptr, layout)
    }
}
#[global_allocator]
static COUNTING: Counting = Counting;
'''
s = s.replace("use std::time::Instant;\n", "use std::time::Instant;\n" + alloc, 1)
old = "fn time<T, F: Fn() -> T>(milliseconds: u64, work: F) -> f64 {\n"
assert s.count(old) == 1
new = old + '''    if milliseconds == 0 {
        black_box(work());
        REQUESTS.store(0, AtomicOrdering::Relaxed);
        BYTES.store(0, AtomicOrdering::Relaxed);
        let start = Instant::now();
        black_box(work());
        let nanoseconds = start.elapsed().as_nanos() as f64;
        eprintln!("COUNT {} {} {}", REQUESTS.load(AtomicOrdering::Relaxed), BYTES.load(AtomicOrdering::Relaxed), nanoseconds);
        return nanoseconds;
    }
'''
s = s.replace(old, new, 1)
path.write_text(s)
print("patched", path)
