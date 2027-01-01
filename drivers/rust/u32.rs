mod submission;
use submission::PLI_KERNEL as kernel;

use std::env;
use std::fs::{File, OpenOptions};
use std::hint::black_box;
use std::io::{self, Read, Write};
use std::time::Instant;

#[inline(never)]
#[no_mangle]
pub fn pli_batch(rows: &[&[u32]], results: &mut [u64]) {
    for (row, result) in rows.iter().zip(results) {
        *result = kernel(row);
    }
}

fn read_words(input: &mut impl Read, count: usize) -> io::Result<Vec<u32>> {
    let mut bytes = vec![0; count * 4];
    input.read_exact(&mut bytes)?;
    Ok(bytes
        .chunks_exact(4)
        .map(|word| u32::from_le_bytes(word.try_into().unwrap()))
        .collect())
}

fn fifo(name: &str) -> io::Result<File> {
    OpenOptions::new().read(true).write(true).open(name)
}

fn perf_command(control: &mut File, ack: &mut File, command: &[u8]) -> io::Result<()> {
    control.write_all(command)?;
    // perf writes a single acknowledgement including the trailing NUL
    let mut reply = [0; 5];
    if ack.read(&mut reply)? != reply.len() || &reply != b"ack\n\0" {
        return Err(io::Error::other("perf control failed"));
    }
    Ok(())
}

fn main() -> io::Result<()> {
    let args: Vec<_> = env::args().collect();
    if args.len() != 2 {
        return Err(io::Error::other("expected one mode"));
    }
    let mode = args[1].as_str();
    let warm = match mode {
        "sample" | "counters" => true,
        "verify" | "end-to-end" => false,
        _ => return Err(io::Error::other("unknown mode")),
    };

    let mut input = io::stdin().lock();
    let header = read_words(&mut input, 2)?;
    let count = header[0] as usize;
    let width = header[1] as usize;
    if !(1..=256).contains(&count) || !(1..=65536).contains(&width) {
        return Err(io::Error::other("invalid dimensions"));
    }
    let lengths = read_words(&mut input, count)?;
    let values = read_words(&mut input, count * width)?;
    if input.read(&mut [0])? != 0 {
        return Err(io::Error::other("expected end of input"));
    }
    let original = values.clone();
    let mut rows = Vec::with_capacity(count);
    for (row, length) in values.chunks_exact(width).zip(lengths) {
        if length as usize > width {
            return Err(io::Error::other("invalid row length"));
        }
        let (data, padding) = row.split_at(length as usize);
        if padding.iter().any(|&value| value != 0) {
            return Err(io::Error::other("nonzero padding"));
        }
        rows.push(data);
    }

    let mut warmup = vec![0; count];
    let mut results = vec![0; count];
    if warm {
        pli_batch(&rows, &mut warmup);
        if black_box(values.as_slice()) != original {
            return Err(io::Error::other("kernel modified input during warmup"));
        }
    }

    let mut elapsed = None;
    if mode == "sample" {
        // Linux Instant uses clock_gettime(CLOCK_MONOTONIC)
        let start = Instant::now();
        pli_batch(&rows, &mut results);
        let ns = start.elapsed().as_nanos();
        if ns == 0 {
            return Err(io::Error::other("nonpositive elapsed time"));
        }
        elapsed = Some(ns);
    } else if mode == "counters" {
        let mut control = fifo("control")?;
        let mut ack = fifo("ack")?;
        perf_command(&mut control, &mut ack, b"enable\n")?;
        pli_batch(&rows, &mut results);
        perf_command(&mut control, &mut ack, b"disable\n")?;
    } else {
        pli_batch(&rows, &mut results);
    }

    if black_box(values.as_slice()) != original {
        return Err(io::Error::other("kernel modified input"));
    }
    if warm && warmup != results {
        return Err(io::Error::other("warmup results differ"));
    }

    let mut output = io::stdout().lock();
    for result in results {
        writeln!(output, "{result}")?;
    }
    output.flush()?;
    if let Some(ns) = elapsed {
        writeln!(io::stderr(), "{ns}")?;
    }
    Ok(())
}
