use candle_core::{Device, Result, Tensor};
use std::{hint::black_box, time::Instant};
fn main() -> Result<()> {
    for n in [7, 8, 17, 1024, 65536, 1048576] {
        for mode in ["ordinary", "mixed", "outside"] {
            if n < 1024 && mode != "ordinary" {
                continue;
            }
            let xs: Vec<f64> = (0..n)
                .map(|i| {
                    if mode == "outside" || (mode == "mixed" && i % 16 == 0) {
                        -701.
                    } else {
                        ((i * 31) % 1009) as f64 / 25. - 20.
                    }
                })
                .collect();
            let t = Tensor::from_slice(&xs, n, &Device::Cpu)?;
            let mut times = vec![];
            for _ in 0..31 {
                let now = Instant::now();
                black_box(t.exp()?);
                times.push(now.elapsed().as_nanos());
            }
            times.sort();
            println!("{n} {mode} {}", times[15]);
        }
    }
    Ok(())
}
