"""Compare map landmarks at the precision stored by NovaCore WorldDocument."""

from struct import pack


def same_scalar(actual, expected):
    # WorldJson serializes 0.09f as 0.0900000036. Both decimals must map to
    # the exact same float. An adjacent representable coordinate still fails.
    return pack("<f", actual) == pack("<f", expected)


def same_vector(actual, expected):
    return len(actual) == len(expected) and all(
        same_scalar(a, b) for a, b in zip(actual, expected)
    )
