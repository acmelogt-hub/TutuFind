// Stand-ins for the few parts of Rattle's std that Rust's lacks, for probar.sh. Not part of the program.

mod rattle_shim {
    pub mod io {
        pub use std::io::{stdin, Read};
        use std::io::Write;

        pub fn write_all(file: u32, bytes: &[u8]) -> std::io::Result<()> {
            assert!(file == 1);
            std::io::stdout().write_all(bytes)
        }
    }

    pub mod env {
        pub struct Args(std::env::ArgsOs);

        pub fn args() -> Args {
            Args(std::env::args_os())
        }

        impl Args {
            pub fn next_bytes(&mut self) -> Option<&'static [u8]> {
                let argument = self.0.next()?.into_encoded_bytes();
                Some(Box::leak(argument.into_boxed_slice()))
            }
        }
    }
}

fn main() {
    std::process::exit(rattle_main() as i32);
}
