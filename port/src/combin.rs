const UMAX: f64 = 4294967295.0;

fn fac(a: f64) -> f64 {
    if !(a >= 0.0) {
        return f64::NAN;
    }
    if a > UMAX {
        return f64::INFINITY;
    }
    let ua = a as u32;
    let mut result: u64 = 1;
    let mut i: u64 = 1;
    while i <= ua as u64 {
        if i > u64::MAX / result {
            return f64::INFINITY;
        }
        result *= i;
        i += 1;
    }
    result as f64
}

fn gcd(mut a: u64, mut b: u64) -> u64 {
    while b != 0 {
        let t = a % b;
        a = b;
        b = t;
    }
    a
}

fn ncr(n: f64, r: f64) -> f64 {
    if !(n >= 0.0) || !(r >= 0.0) || n < r {
        return f64::NAN;
    }
    if n > UMAX || r > UMAX {
        return f64::INFINITY;
    }
    let un: u64 = (n as u32) as u64;
    let mut ur: u64 = (r as u32) as u64;
    let mut result: u64 = 1;
    if ur > un / 2 {
        ur = un - ur;
    }
    let mut i: u64 = 1;
    while i <= ur {
        let mut m = un - ur + i;
        let g = gcd(result, i);
        result /= g;
        m /= i / g;
        if result > u64::MAX / m {
            return f64::INFINITY;
        }
        result *= m;
        i += 1;
    }
    result as f64
}

fn npr(n: f64, r: f64) -> f64 {
    ncr(n, r) * fac(r)
}

pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    if input.len() != 17 || input[0] > 2 {
        return Err(());
    }
    let mut ab = [0u8; 8];
    ab.copy_from_slice(&input[1..9]);
    let a = f64::from_le_bytes(ab);
    let mut bb = [0u8; 8];
    bb.copy_from_slice(&input[9..17]);
    let b = f64::from_le_bytes(bb);
    let v = match input[0] {
        0 => fac(a),
        1 => ncr(a, b),
        _ => npr(a, b),
    };
    let bits: u64 = if v.is_nan() { f64::NAN.to_bits() } else { v.to_bits() };
    out[..8].copy_from_slice(&bits.to_le_bytes());
    Ok(8)
}
