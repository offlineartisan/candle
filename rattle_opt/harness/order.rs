use candle_core::{Device, Result, Tensor};

fn main() -> Result<()> {
    let x = -0.35769999999999974_f64;
    let y = f64::from_bits(x.to_bits() - 1);
    assert!(x < y);
    let mut values = [x; 32];
    values[0] = -701.0;
    values[16..].fill(y);
    let output = Tensor::from_slice(&values, 32, &Device::Cpu)?
        .exp()?
        .to_vec1::<f64>()?;
    println!("inputs {x:.17} < {y:.17}");
    println!(
        "scalar {:016x} {:016x}",
        x.exp().to_bits(),
        y.exp().to_bits()
    );
    println!(
        "tensor {:016x} {:016x}",
        output[15].to_bits(),
        output[16].to_bits()
    );
    assert!(
        output[15] <= output[16],
        "exp decreased at the block boundary"
    );
    Ok(())
}
