"""
Generate comprehensive test cases for xv6 math library
Usage: python3 generate_math_tests.py > test_data.h
"""

import math
import random

def generate_sqrtf_tests():
    """Generate sqrt test cases"""
    tests = []
    
    # Edge cases
    tests.append([0.0, 0.0])  # sqrt(0)
    tests.append([-1.0, float('nan')])  # sqrt(negative) = NaN
    tests.append([-5.5, float('nan')])
    
    # Perfect squares
    for i in [1, 4, 9, 16, 25, 36, 49, 64, 81, 100, 144, 169, 196, 225]:
        tests.append([float(i), math.sqrt(i)])
    
    # Small positive numbers
    for x in [0.01, 0.1, 0.25, 0.5, 0.75]:
        tests.append([x, math.sqrt(x)])
    
    # Regular numbers
    for x in [2.0, 3.0, 5.0, 7.0, 10.0, 15.0, 20.0, 50.0]:
        tests.append([x, math.sqrt(x)])
    
    # Very small numbers
    for x in [1e-6, 1e-5, 1e-4, 1e-3, 1e-2]:
        tests.append([x, math.sqrt(x)])
    
    # Large numbers
    for x in [1000.0, 10000.0, 100000.0, 1000000.0]:
        tests.append([x, math.sqrt(x)])
    
    # Random cases
    random.seed(42)
    for _ in range(20):
        x = random.uniform(0.1, 1000.0)
        tests.append([x, math.sqrt(x)])
    
    return tests

def generate_expf_tests():
    """Generate exp test cases"""
    tests = []
    
    # Edge cases
    tests.append([0.0, 1.0])  # exp(0) = 1
    tests.append([1.0, math.e])  # exp(1) = e
    tests.append([-1.0, 1.0/math.e])  # exp(-1) = 1/e
    
    # Overflow cases (will return infinity)
    tests.append([100.0, float('inf')])
    tests.append([150.0, float('inf')])
    
    # Underflow cases (will return 0)
    tests.append([-100.0, 0.0])
    tests.append([-150.0, 0.0])
    
    # Small positive
    for x in [0.1, 0.2, 0.5, 0.7, 0.9]:
        tests.append([x, math.exp(x)])
    
    # Small negative
    for x in [-0.1, -0.2, -0.5, -0.7, -0.9]:
        tests.append([x, math.exp(x)])
    
    # Medium positive
    for x in [2.0, 3.0, 4.0, 5.0, 10.0]:
        tests.append([x, math.exp(x)])
    
    # Medium negative
    for x in [-2.0, -3.0, -4.0, -5.0, -10.0]:
        tests.append([x, math.exp(x)])
    
    # Around overflow/underflow boundaries
    for x in [85.0, 86.0, 87.0, 88.0]:
        tests.append([x, math.exp(x)])
    for x in [-85.0, -86.0, -87.0]:
        tests.append([x, math.exp(x)])
    
    # Random cases
    random.seed(42)
    for _ in range(30):
        x = random.uniform(-20.0, 20.0)
        tests.append([x, math.exp(x)])
    
    return tests

def generate_powf_tests():
    """Generate pow test cases"""
    tests = []
    
    # Edge cases
    tests.append([0.0, 0.0, 1.0])  # 0^0 = 1 (C standard)
    tests.append([2.0, 0.0, 1.0])  # x^0 = 1
    tests.append([0.0, 2.0, 0.0])  # 0^x = 0
    tests.append([1.0, 5.0, 1.0])  # 1^x = 1
    tests.append([5.0, 1.0, 5.0])  # x^1 = x
    tests.append([0.0, -2.0, float('inf')])  # 0^(-x) = inf
    
    # Integer exponents
    for base in [2.0, 3.0, 5.0, 10.0]:
        for exp in [2, 3, 4, 5, 10]:
            tests.append([base, float(exp), math.pow(base, exp)])
    
    # Negative integer exponents
    for base in [2.0, 3.0, 5.0]:
        for exp in [-1, -2, -3]:
            tests.append([base, float(exp), math.pow(base, exp)])
    
    # Fractional exponents
    for base in [2.0, 4.0, 9.0, 16.0, 25.0]:
        for exp in [0.5, 1.5, 2.5]:
            tests.append([base, exp, math.pow(base, exp)])
    
    # Negative bases with integer exponents
    for base in [-2.0, -3.0, -5.0]:
        for exp in [2, 3, 4, 5]:
            tests.append([base, float(exp), math.pow(base, exp)])
    
    # Negative bases with fractional exponents (should give NaN)
    tests.append([-2.0, 0.5, float('nan')])
    tests.append([-4.0, 1.5, float('nan')])
    
    # Small bases
    for base in [0.1, 0.5, 0.9]:
        for exp in [2.0, 3.0, 0.5]:
            tests.append([base, exp, math.pow(base, exp)])
    
    # Random cases
    random.seed(42)
    for _ in range(20):
        base = random.uniform(0.1, 10.0)
        exp = random.uniform(-3.0, 3.0)
        tests.append([base, exp, math.pow(base, exp)])
    
    return tests

def generate_sinf_tests():
    """Generate sin test cases"""
    tests = []
    
    # Critical angles
    tests.append([0.0, 0.0])  # sin(0)
    tests.append([math.pi/6, 0.5])  # sin(30°)
    tests.append([math.pi/4, math.sqrt(2)/2])  # sin(45°)
    tests.append([math.pi/3, math.sqrt(3)/2])  # sin(60°)
    tests.append([math.pi/2, 1.0])  # sin(90°)
    tests.append([2*math.pi/3, math.sqrt(3)/2])  # sin(120°)
    tests.append([3*math.pi/4, math.sqrt(2)/2])  # sin(135°)
    tests.append([5*math.pi/6, 0.5])  # sin(150°)
    tests.append([math.pi, 0.0])  # sin(180°)
    tests.append([3*math.pi/2, -1.0])  # sin(270°)
    tests.append([2*math.pi, 0.0])  # sin(360°)
    
    # Negative angles
    tests.append([-math.pi/6, -0.5])
    tests.append([-math.pi/4, -math.sqrt(2)/2])
    tests.append([-math.pi/3, -math.sqrt(3)/2])
    tests.append([-math.pi/2, -1.0])
    tests.append([-math.pi, 0.0])
    
    # Large multiples of π
    for mult in [3, 4, 5, 6, 10, 20]:
        tests.append([mult * math.pi, math.sin(mult * math.pi)])
        tests.append([mult * math.pi + math.pi/4, math.sin(mult * math.pi + math.pi/4)])
    
    # Very large angles (test argument reduction)
    for angle in [100.0, 500.0, 1000.0]:
        tests.append([angle, math.sin(angle)])
    
    # Small angles (near zero)
    for x in [0.01, 0.05, 0.1, 0.2]:
        tests.append([x, math.sin(x)])
        tests.append([-x, math.sin(-x)])
    
    # Random angles
    random.seed(42)
    for _ in range(25):
        x = random.uniform(-10*math.pi, 10*math.pi)
        tests.append([x, math.sin(x)])
    
    return tests

def generate_cosf_tests():
    """Generate cos test cases"""
    tests = []
    
    # Critical angles
    tests.append([0.0, 1.0])  # cos(0)
    tests.append([math.pi/6, math.sqrt(3)/2])  # cos(30°)
    tests.append([math.pi/4, math.sqrt(2)/2])  # cos(45°)
    tests.append([math.pi/3, 0.5])  # cos(60°)
    tests.append([math.pi/2, 0.0])  # cos(90°)
    tests.append([2*math.pi/3, -0.5])  # cos(120°)
    tests.append([3*math.pi/4, -math.sqrt(2)/2])  # cos(135°)
    tests.append([5*math.pi/6, -math.sqrt(3)/2])  # cos(150°)
    tests.append([math.pi, -1.0])  # cos(180°)
    tests.append([3*math.pi/2, 0.0])  # cos(270°)
    tests.append([2*math.pi, 1.0])  # cos(360°)
    
    # Negative angles (cos is even function)
    tests.append([-math.pi/6, math.sqrt(3)/2])
    tests.append([-math.pi/4, math.sqrt(2)/2])
    tests.append([-math.pi/3, 0.5])
    tests.append([-math.pi/2, 0.0])
    tests.append([-math.pi, -1.0])
    
    # Large multiples of π
    for mult in [3, 4, 5, 6, 10, 20]:
        tests.append([mult * math.pi, math.cos(mult * math.pi)])
        tests.append([mult * math.pi + math.pi/4, math.cos(mult * math.pi + math.pi/4)])
    
    # Very large angles (test argument reduction)
    for angle in [100.0, 500.0, 1000.0]:
        tests.append([angle, math.cos(angle)])
    
    # Small angles (near zero)
    for x in [0.01, 0.05, 0.1, 0.2]:
        tests.append([x, math.cos(x)])
        tests.append([-x, math.cos(-x)])
    
    # Random angles
    random.seed(42)
    for _ in range(25):
        x = random.uniform(-10*math.pi, 10*math.pi)
        tests.append([x, math.cos(x)])
    
    return tests

def generate_fabsf_tests():
    """Generate fabs test cases"""
    tests = []
    
    # Edge cases
    tests.append([0.0, 0.0])
    tests.append([-0.0, 0.0])
    
    # Positive numbers
    for x in [0.1, 1.0, 5.5, 10.0, 100.0, 1000.0]:
        tests.append([x, x])
    
    # Negative numbers
    for x in [-0.1, -1.0, -5.5, -10.0, -100.0, -1000.0]:
        tests.append([x, -x])
    
    # Random cases
    random.seed(42)
    for _ in range(20):
        x = random.uniform(-1000.0, 1000.0)
        tests.append([x, abs(x)])
    
    return tests

def format_test_array(tests, name, args_count):
    """Format test array as C code"""
    output = f"// Test cases for {name}\n"
    output += f"float {name}_tests[][{args_count + 1}] = {{\n"
    
    for test in tests:
        output += "    {"
        for i, val in enumerate(test):
            if math.isnan(val):
                output += "0.0f/0.0f"  # NaN
            elif math.isinf(val):
                if val > 0:
                    output += "1.0f/0.0f"  # +Inf
                else:
                    output += "-1.0f/0.0f"  # -Inf
            else:
                output += f"{val}f"
            
            if i < len(test) - 1:
                output += ", "
        output += "},\n"
    
    output += "};\n"
    output += f"int {name}_count = sizeof({name}_tests) / sizeof({name}_tests[0]);\n\n"
    return output

def main():
    print("// Auto-generated test data for xv6 math library")
    print("// Generated by generate_math_tests.py\n")
    print("#ifndef TEST_DATA_H")
    print("#define TEST_DATA_H\n")
    
    # Generate all test cases
    sqrtf_tests = generate_sqrtf_tests()
    expf_tests = generate_expf_tests()
    powf_tests = generate_powf_tests()
    sinf_tests = generate_sinf_tests()
    cosf_tests = generate_cosf_tests()
    fabsf_tests = generate_fabsf_tests()
    
    # Output statistics
    print(f"// Test case counts:")
    print(f"// sqrtf: {len(sqrtf_tests)}")
    print(f"// expf: {len(expf_tests)}")
    print(f"// powf: {len(powf_tests)}")
    print(f"// sinf: {len(sinf_tests)}")
    print(f"// cosf: {len(cosf_tests)}")
    print(f"// fabsf: {len(fabsf_tests)}")
    print(f"// Total: {len(sqrtf_tests) + len(expf_tests) + len(powf_tests) + len(sinf_tests) + len(cosf_tests) + len(fabsf_tests)}\n")
    
    # Format as C arrays
    print(format_test_array(sqrtf_tests, "sqrtf", 2))
    print(format_test_array(expf_tests, "expf", 2))
    print(format_test_array(powf_tests, "powf", 3))
    print(format_test_array(sinf_tests, "sinf", 2))
    print(format_test_array(cosf_tests, "cosf", 2))
    print(format_test_array(fabsf_tests, "fabsf", 2))
    
    print("#endif // TEST_DATA_H")

if __name__ == "__main__":
    main()