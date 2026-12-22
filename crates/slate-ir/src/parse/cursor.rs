use super::ParseError;
use crate::BindingId;

pub(super) type Result<T> = std::result::Result<T, ParseError>;

pub(super) struct Cursor<'a> {
    text: &'a str,
    pos: usize,
}

fn is_word_char(c: char) -> bool {
    c.is_ascii_alphanumeric() || c == '_'
}

impl<'a> Cursor<'a> {
    pub(super) fn new(text: &'a str) -> Self {
        Self { text, pos: 0 }
    }

    pub(super) fn pos(&self) -> usize {
        self.pos
    }

    pub(super) fn reset(&mut self, pos: usize) {
        self.pos = pos;
    }

    pub(super) fn rest(&self) -> &'a str {
        &self.text[self.pos..]
    }

    pub(super) fn error(&self, message: impl Into<String>) -> ParseError {
        ParseError::Syntax {
            message: message.into(),
            at: (self.pos, 0).into(),
        }
    }

    pub(super) fn unsupported(&self, construct: impl Into<String>) -> ParseError {
        ParseError::Unsupported {
            construct: construct.into(),
            at: (self.pos, 0).into(),
        }
    }

    pub(super) fn skip_spaces(&mut self) {
        let rest = self.rest();
        let trimmed = rest.trim_start_matches([' ', '\t']);
        self.pos += rest.len() - trimmed.len();
    }

    pub(super) fn peek(&mut self, token: &str) -> bool {
        self.skip_spaces();
        self.rest().starts_with(token)
    }

    pub(super) fn eat(&mut self, token: &str) -> bool {
        if self.peek(token) {
            self.pos += token.len();
            true
        } else {
            false
        }
    }

    pub(super) fn expect(&mut self, token: &str) -> Result<()> {
        if self.eat(token) {
            Ok(())
        } else {
            let found: String = self.rest().chars().take(24).collect();
            Err(self.error(format!("expected `{token}`, found `{found}`")))
        }
    }

    pub(super) fn peek_word(&mut self, word: &str) -> bool {
        self.peek(word)
            && !self.rest()[word.len()..]
                .chars()
                .next()
                .is_some_and(is_word_char)
    }

    pub(super) fn eat_word(&mut self, word: &str) -> bool {
        if self.peek_word(word) {
            self.pos += word.len();
            true
        } else {
            false
        }
    }

    pub(super) fn expect_word(&mut self, word: &str) -> Result<()> {
        if self.eat_word(word) {
            Ok(())
        } else {
            Err(self.error(format!("expected `{word}`")))
        }
    }

    pub(super) fn word(&mut self) -> Result<&'a str> {
        self.skip_spaces();
        let rest = self.rest();
        let length = rest.find(|c: char| !is_word_char(c)).unwrap_or(rest.len());
        if length == 0 {
            let found: String = rest.chars().take(24).collect();
            return Err(self.error(format!("expected a word, found `{found}`")));
        }
        self.pos += length;
        Ok(&rest[..length])
    }

    pub(super) fn until(&mut self, stops: &[char]) -> &'a str {
        let rest = self.rest();
        let length = rest
            .find(|c: char| stops.contains(&c))
            .unwrap_or(rest.len());
        self.pos += length;
        &rest[..length]
    }

    pub(super) fn number<T: std::str::FromStr>(&mut self) -> Result<T> {
        self.skip_spaces();
        let rest = self.rest();
        let sign = usize::from(rest.starts_with('-'));
        let length = sign
            + rest[sign..]
                .find(|c: char| !c.is_ascii_digit())
                .unwrap_or(rest.len() - sign);
        let digits = &rest[..length];
        let value = digits
            .parse()
            .map_err(|_| self.error(format!("expected a number, found `{digits}`")))?;
        self.pos += length;
        Ok(value)
    }

    pub(super) fn hex_u128(&mut self) -> Result<u128> {
        self.expect("0x")?;
        let rest = self.rest();
        let length = rest
            .find(|c: char| !c.is_ascii_hexdigit())
            .unwrap_or(rest.len());
        let value = u128::from_str_radix(&rest[..length], 16)
            .map_err(|_| self.error("expected hex digits"))?;
        self.pos += length;
        Ok(value)
    }

    pub(super) fn binding(&mut self) -> Result<BindingId> {
        self.expect("%")?;
        Ok(BindingId(self.number()?))
    }

    pub(super) fn boolean(&mut self) -> Result<bool> {
        if self.eat_word("true") {
            Ok(true)
        } else if self.eat_word("false") {
            Ok(false)
        } else {
            Err(self.error("expected `true` or `false`"))
        }
    }

    pub(super) fn string(&mut self) -> Result<String> {
        self.expect("\"")?;
        let mut out = String::new();
        let mut chars = self.rest().char_indices();
        while let Some((offset, c)) = chars.next() {
            match c {
                '"' => {
                    self.pos += offset + 1;
                    return Ok(out);
                }
                '\\' => {
                    let Some((_, escape)) = chars.next() else {
                        break;
                    };
                    out.push(match escape {
                        'n' => '\n',
                        'r' => '\r',
                        't' => '\t',
                        '0' => '\0',
                        '\\' | '"' | '\'' => escape,
                        'u' => {
                            let mut code = String::new();
                            for (_, c) in chars.by_ref() {
                                match c {
                                    '{' => {}
                                    '}' => break,
                                    c => code.push(c),
                                }
                            }
                            u32::from_str_radix(&code, 16)
                                .ok()
                                .and_then(char::from_u32)
                                .ok_or_else(|| self.error("bad unicode escape"))?
                        }
                        _ => return Err(self.error(format!("unknown escape `\\{escape}`"))),
                    });
                }
                c => out.push(c),
            }
        }
        Err(self.error("unterminated string"))
    }

    pub(super) fn line_indent(&self) -> Option<usize> {
        let rest = self.rest();
        if rest.is_empty() {
            return None;
        }
        Some(rest.len() - rest.trim_start_matches(' ').len())
    }

    pub(super) fn line_at(&self, indent: usize, start: &str) -> bool {
        self.line_indent() == Some(indent) && self.rest()[indent..].starts_with(start)
    }

    pub(super) fn indent(&mut self, indent: usize) -> Result<()> {
        if self.line_indent() == Some(indent) {
            self.pos += indent;
            Ok(())
        } else {
            Err(self.error(format!("expected a line indented {indent} spaces")))
        }
    }

    pub(super) fn newline(&mut self) -> Result<()> {
        self.skip_spaces();
        if self.eat("\r\n") || self.eat("\n") || self.rest().is_empty() {
            Ok(())
        } else {
            let found: String = self.rest().chars().take(24).collect();
            Err(self.error(format!("expected end of line, found `{found}`")))
        }
    }

    pub(super) fn skip_blank_lines(&mut self) {
        loop {
            let rest = self.rest();
            let line_end = rest.find('\n').map_or(rest.len(), |end| end + 1);
            let trimmed = rest[..line_end].trim();
            if line_end == 0 || (!trimmed.is_empty() && !trimmed.starts_with("//")) {
                return;
            }
            self.pos += line_end;
        }
    }
}
