use std::result::Result;

use execution::execute;

mod ubuild;
mod cmds;
mod execution;

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let cmd = cmds::main();

    match cmd {
        Ok(cmd) => {
            execute(cmd)?;
        },
        Err(e) => {
            println!("{}", e);
        }
    }
    Ok(())
}
