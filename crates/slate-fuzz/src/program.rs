use crate::interp::{Outcome, Stop};
use crate::slate;
use miette::{NamedSource, Report};
use slate_ir::Module;
use slate_parser::files::{Files, decode_source_bytes, display_path};
use std::path::Path;

pub struct Program {
    pub module: Module,
    #[allow(dead_code)] // kept for slate_analysis::Program::new (fact checks)
    pub files: Files,
    text: String,
    main_file: Option<u32>,
}

impl Program {
    pub fn load(path: &Path, args: &[String]) -> Result<Self, String> {
        let text = std::fs::read_to_string(path)
            .map_err(|error| format!("{}: {error}", path.display()))?;
        let (module, files, main_file) =
            if path.extension().is_some_and(|extension| extension == "ir") {
                let module = slate_ir::parse::parse_module(&text)
                    .map_err(|error| format!("{}: {error}", path.display()))?;
                (module, Files::new(), None)
            } else {
                slate::lower(args, path)?
            };
        Ok(Self {
            module,
            files,
            text,
            main_file,
        })
    }

    pub fn describe(&self, outcome: &Outcome) -> String {
        match outcome {
            Ok(Some(value)) => format!("return {value}"),
            Ok(None) => "return void".to_owned(),
            Err(stop) => {
                let line = stop
                    .location()
                    .filter(|loc| Some(loc.file.0) == self.main_file)
                    .and_then(|loc| self.text.get(..loc.offset))
                    .map(|before| format!(" at line {}", before.matches('\n').count() + 1));
                format!("{stop}{}", line.unwrap_or_default())
            }
        }
    }

    pub fn diagnostic(&self, stop: Stop) -> Report {
        let source = stop.location().and_then(|loc| {
            let path = self.files.get_path(loc.file)?;
            let text = if Some(loc.file.0) == self.main_file {
                self.text.clone()
            } else {
                decode_source_bytes(&std::fs::read(path).ok()?)
            };
            text.get(loc.offset..loc.end())?;
            Some(NamedSource::new(display_path(path), text).with_language("C"))
        });
        let report = Report::new(stop);
        match source {
            Some(source) => report.with_source_code(source),
            None => report,
        }
    }
}
