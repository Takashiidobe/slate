use fastrand::Rng;

pub trait RandomExt {
    fn pick<'a, T>(&mut self, items: &'a [T]) -> &'a T;
    fn bool_with(&mut self, probability: f64) -> bool;
}

impl RandomExt for Rng {
    fn pick<'a, T>(&mut self, items: &'a [T]) -> &'a T {
        &items[self.usize(0..items.len())]
    }

    fn bool_with(&mut self, probability: f64) -> bool {
        self.f64() < probability
    }
}
