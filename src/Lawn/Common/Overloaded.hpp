#pragma once

// Combines lambdas into a visitor for std::visit.
template <typename... Alternatives>
struct Overloaded : Alternatives... {
  using Alternatives::operator()...;
};
