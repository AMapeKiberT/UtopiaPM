use std::collections::HashMap;


/// Easier macro to add to the hashmap using a vector of strings
macro_rules! add_hash {
    ($map:expr, $kv:expr) => {
        $kv.iter().for_each(|(k, v)| {
            $map.insert(k.to_vec(), v.to_string());
        });
    };
}

/// Defines the commands and their aliases
/// Does error handling. [Kinda finished]
pub fn main() -> Result<String, Box<dyn std::error::Error>> {
    let mut hash: HashMap<Vec<&str>,String> = HashMap::new();
    add_hash!(hash, vec![
        (vec!["add", "inst", "install", "-i"], "install"),
        (vec!["rem", "rm", "remove", "unin", "uninstall", "-u", "delete", "del"], "remove"),
        (vec!["clear","cls","clr","cln", "-cl"], "clean"),
        (vec!["help", "cmds", "commands", "-h"], "help"),
    ]);
    
    let args = std::env::args();
    let args = [&args.collect::<Vec<String>>()[1..]].concat();
    if args.len() < 1 {
        return Err("\x1b[1m\x1b[31mFatal. \x1b[39mNo commands specified [help for the list of commands]\x1b[22m".into());
    }
    for (k, v) in hash.iter() {
        if k.contains(&args[0].as_str()) {
            let cmd = v;
            
            let cmd = vec![cmd.to_string(), args[1..].join(" ")].join(" ");
            return Ok(cmd);
        }
    }
    return Err("\x1b[1m\x1b[31mFatal. \x1b[39mCommand not found [help for the list of commands]\x1b[22m".into());
}