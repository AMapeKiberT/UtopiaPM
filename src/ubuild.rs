use std::error::Error;

/// Parses the ubuild.yaml file and returns the struct with the parsed data.

#[allow(dead_code)]
#[allow(unused_variables)]
pub struct Ubuild {
    pub name: String,
    pub version: String,
    pub dependencies: Vec<String>,
    pub source: String,
    pub source_type: String,
    pub source_args: String,
    pub build: Vec<String>,
    pub install: Vec<String>,
    pub uninstall: Vec<String>,
    pub desktop: String
}

pub fn parse_ubuild(ubuild: &str) -> Result<Ubuild, Box<dyn Error>> {

    let settings = config::Config::builder()
        .add_source(config::File::with_name(ubuild))
        .build()?;

    let name = settings.get_string("name")
        .map_err(|_| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'name'\x1b[22m".into()))?;
    let version = settings.get_string("version")
        .map_err(|_| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'version'\x1b[22m".into()))?;
    let source = settings.get_table("source")
        .map_err(|_| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'source'\x1b[22m".into()))?
        .into_iter().map(|(k, v)| (k.to_string(), v.to_string())).collect::<Vec<(String, String)>>();
    let source_url = source.iter().find(|(k, _)| k == "url")
        .ok_or_else(|| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'url' in source\x1b[22m".into()))?.1.to_string();
    let source_type = source.iter().find(|(k, _)| k == "type")
        .ok_or_else(|| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'type' in source\x1b[22m".into()))?.1.to_string();
    let source_args = source.iter().find(|(k, _)| k == "args").map(|(_, v)| v.to_string()).unwrap_or_default();
    let build = if source_type == "bin" {
        settings.get_array("build").unwrap_or_default().into_iter().map(|i| i.to_string()).collect::<Vec<String>>()
    } else {
        settings.get_array("build")
            .map_err(|_| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'build'\x1b[22m".into()))?
            .into_iter().map(|i| i.to_string()).collect::<Vec<String>>()
    };
    let install = settings.get_array("install")
        .map_err(|_| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'install'\x1b[22m".into()))?
        .into_iter().map(|i| i.to_string()).collect::<Vec<String>>();
    let uninstall = settings.get_array("uninstall")
        .map_err(|_| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'uninstall'\x1b[22m".into()))?
        .into_iter().map(|i| i.to_string()).collect::<Vec<String>>();
    let dependencies = settings.get_array("dependencies")
        .map_err(|_| config::ConfigError::Message("\x1b[1m\x1b[31mFatal. \x1b[39mUbuild missing 'dependencies'\x1b[22m".into()))?
        .into_iter().map(|i| i.to_string()).collect::<Vec<String>>();
    let desktop = settings.get_string("desktop").unwrap_or_default();
    // println!("{0:#?}", settings.get_string("desktop"));

    Ok(Ubuild {
        name,
        version,
        dependencies,
        source: source_url,
        source_type,
        source_args,
        build,
        install,
        uninstall,
        desktop
    })

}

pub fn install(ubuild: Ubuild) -> Result<(), Box<dyn Error>> {
    eprintln!("\x1b[1mInstalling {0}...\x1b[22m", ubuild.name);
    if ubuild.source_type == "git" {
        eprintln!("\x1b[1mCloning {0}...\x1b[22m", ubuild.source);
    } else {
        eprintln!("\x1b[1mDownloading from {0}...\x1b[22m", ubuild.source);
    }
    Ok(())
}