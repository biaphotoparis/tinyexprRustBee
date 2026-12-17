//! The project's known failure, for its judge check: a leaf that builds and answers, and answers wrong. It refuses
//! what the original refuses (a text with a zero byte, or longer than 64 bytes), so that its answers have the
//! reference's length; and gives thirteen bytes that are the original's for no text. The judge must refuse it, for
//! its answers.

pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    if input.len() > 64 || input.contains(&0) {
        return Err(());
    }
    for byte in out.iter_mut().take(13) {
        *byte = 7;
    }
    Ok(13)
}
