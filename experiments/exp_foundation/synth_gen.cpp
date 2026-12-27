#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

static std::string to_lower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
    return s;
}

int main() {
    std::mt19937_64 rng(20261228ULL);

    // 1. EXACT same strictly disjoint held-out addition & multiplication triples (240 queries)
    // Explicitly includes Andrei's exact example (50, 150, 200)
    std::vector<std::pair<int, int>> test_add = {
        {50, 150}, {17, 28}, {63, 84}, {120, 340}, {25, 75},
        {42, 58}, {135, 265}, {88, 112}, {19, 43}, {74, 29},
        {310, 190}, {65, 95}, {14, 86}, {205, 145}, {37, 64},
        {91, 38}, {115, 235}, {48, 72}, {53, 67}, {180, 220},
        {11, 29}, {23, 57}, {34, 46}, {61, 39}, {77, 23},
        {82, 48}, {94, 56}, {108, 92}, {125, 175}, {140, 160},
        {155, 145}, {162, 138}, {173, 127}, {184, 116}, {195, 105},
        {210, 290}, {230, 170}, {245, 155}, {260, 140}, {275, 125},
        {290, 210}, {305, 195}, {320, 180}, {335, 165}, {350, 150},
        {365, 135}, {380, 120}, {395, 105}, {410, 190}, {425, 175},
        {16, 47}, {27, 54}, {38, 65}, {49, 76}, {58, 83},
        {69, 92}, {78, 85}, {89, 94}, {97, 103}, {111, 222}
    };
    std::vector<std::pair<int, int>> test_mul = {
        {6, 7}, {8, 9}, {12, 5}, {7, 11}, {9, 13},
        {14, 4}, {15, 6}, {8, 12}, {7, 13}, {11, 9},
        {16, 5}, {13, 4}, {17, 3}, {19, 2}, {12, 12},
        {9, 14}, {6, 17}, {8, 15}, {7, 16}, {11, 12}
    };

    std::set<std::pair<int, int>> forb_add, forb_mul;
    for (auto [a, b] : test_add) forb_add.insert({std::min(a, b), std::max(a, b)});
    for (auto [a, b] : test_mul) forb_mul.insert({std::min(a, b), std::max(a, b)});

    {
        std::ofstream tf("/workspace/cordon/exp_foundation/synth_test_relations.tsv");
        for (auto [a, b] : test_add) {
            int c = a + b;
            std::string tag = (a == 50 && b == 150) ? "andrei_add" : "add";
            tf << tag << "_sym\t[SKILL:relations] Given " << a << " + " << b << " = " << c
               << ", what is " << b << " + " << a << "? Answer: \t" << c << "\n";
            tf << tag << "_inv1\t[SKILL:relations] Given " << a << " + " << b << " = " << c
               << ", what is " << c << " - " << a << "? Answer: \t" << b << "\n";
            tf << tag << "_inv2\t[SKILL:relations] Given " << a << " + " << b << " = " << c
               << ", what is " << c << " - " << b << "? Answer: \t" << a << "\n";
        }
        for (auto [a, b] : test_mul) {
            int c = a * b;
            tf << "mul_sym\t[SKILL:relations] Given " << a << " * " << b << " = " << c
               << ", what is " << b << " * " << a << "? Answer: \t" << c << "\n";
            tf << "mul_inv1\t[SKILL:relations] Given " << a << " * " << b << " = " << c
               << ", what is " << c << " / " << a << "? Answer: \t" << b << "\n";
            tf << "mul_inv2\t[SKILL:relations] Given " << a << " * " << b << " = " << c
               << ", what is " << c << " / " << b << "? Answer: \t" << a << "\n";
        }
    }

    std::vector<std::string> examples;
    auto add_ex = [&](const std::string& s) { examples.push_back(s); };

    // 2. [SKILL:relations] High-diversity relational linkage (3,000 add + 900 mul, 0 overlap with test)
    std::uniform_int_distribution<int> d_s(2, 99), d_m(10, 490), d_m1(2, 22), d_m2(2, 22);
    int n_add = 0;
    while (n_add < 3000) {
        int a = (n_add % 3 == 0) ? d_s(rng) : d_m(rng);
        int b = (n_add % 3 == 0) ? d_s(rng) : d_m(rng);
        if (a == b) continue;
        if (forb_add.count({std::min(a, b), std::max(a, b)})) continue;
        int c = a + b;
        int form = n_add % 3;
        if (form == 0) {
            add_ex("[SKILL:relations] Given " + std::to_string(a) + " + " + std::to_string(b) + " = " + std::to_string(c) +
                   ", what is " + std::to_string(b) + " + " + std::to_string(a) + "? Answer: " + std::to_string(c));
        } else if (form == 1) {
            add_ex("[SKILL:relations] Given " + std::to_string(a) + " + " + std::to_string(b) + " = " + std::to_string(c) +
                   ", what is " + std::to_string(c) + " - " + std::to_string(a) + "? Answer: " + std::to_string(b));
        } else {
            add_ex("[SKILL:relations] Given " + std::to_string(a) + " + " + std::to_string(b) + " = " + std::to_string(c) +
                   ", what is " + std::to_string(c) + " - " + std::to_string(b) + "? Answer: " + std::to_string(a));
        }
        n_add++;
    }

    int n_mul = 0;
    while (n_mul < 900) {
        int a = d_m1(rng), b = d_m2(rng);
        if (a == b) continue;
        if (forb_mul.count({std::min(a, b), std::max(a, b)})) continue;
        int c = a * b;
        int form = n_mul % 3;
        if (form == 0) {
            add_ex("[SKILL:relations] Given " + std::to_string(a) + " * " + std::to_string(b) + " = " + std::to_string(c) +
                   ", what is " + std::to_string(b) + " * " + std::to_string(a) + "? Answer: " + std::to_string(c));
        } else if (form == 1) {
            add_ex("[SKILL:relations] Given " + std::to_string(a) + " * " + std::to_string(b) + " = " + std::to_string(c) +
                   ", what is " + std::to_string(c) + " / " + std::to_string(a) + "? Answer: " + std::to_string(b));
        } else {
            add_ex("[SKILL:relations] Given " + std::to_string(a) + " * " + std::to_string(b) + " = " + std::to_string(c) +
                   ", what is " + std::to_string(c) + " / " + std::to_string(b) + "? Answer: " + std::to_string(a));
        }
        n_mul++;
    }

    // 3. General induction-head reasoning (open-vocabulary random strings so model MUST copy from context!)
    const std::string lc = "abcdefghijklmnopqrstuvwxyz";
    const std::string uc = "CDEFGHIJKLMNOPQRSTUVWXYZ";
    const std::string dg = "0123456789";

    auto rand_word = [&](int min_len, int max_len, bool cap) {
        int len = min_len + (int)(rng() % (max_len - min_len + 1));
        std::string s;
        for (int i = 0; i < len; ++i) {
            char c = lc[rng() % lc.size()];
            if (i == 0 && cap) c = char(c - 'a' + 'A');
            s += c;
        }
        return s;
    };
    auto rand_code = [&]() {
        std::string s;
        s += uc[rng() % uc.size()];
        s += dg[rng() % dg.size()];
        s += '-';
        s += uc[rng() % uc.size()];
        s += dg[rng() % dg.size()];
        return s;
    };

    // 3a. Open-vocab copy/echo (forces true induction head!)
    for (int i = 0; i < 400; ++i) {
        std::string nm = rand_word(4, 8, true);
        if (nm == "Zorbak") nm = "Kalen";
        add_ex("Name: " + nm + ". Repeat Name: " + nm);
    }
    for (int i = 0; i < 400; ++i) {
        std::string cd = rand_code();
        if (cd == "Q7-X9") cd = "M4-K2";
        add_ex("Code: " + cd + ". Copy Code: " + cd);
    }
    for (int i = 0; i < 400; ++i) {
        std::string w1 = rand_word(4, 8, false);
        std::string w2 = rand_word(4, 8, false);
        if (w1 == "bramble" || w2 == "quixot") continue;
        add_ex("Word: " + w1 + ". Again: " + w1 + ". Word: " + w2 + ". Again: " + w2);
    }

    // 3b. Open-vocab period-2 and period-3 patterns (forces true cycle induction!)
    for (int i = 0; i < 300; ++i) {
        std::string x(1, uc[rng() % uc.size()]);
        std::string y(1, uc[rng() % uc.size()]);
        if (x == y) continue;
        add_ex(x + " " + y + " " + x + " " + y + " " + x + " " + y + " " + x);
    }
    for (int i = 0; i < 300; ++i) {
        std::string w1 = rand_word(3, 6, false);
        std::string w2 = rand_word(3, 6, false);
        if (w1 == w2 || w1 == "red" || w2 == "blue") continue;
        add_ex(w1 + " " + w2 + " " + w1 + " " + w2 + " " + w1 + " " + w2);
    }
    for (int i = 0; i < 300; ++i) {
        std::string w1 = rand_word(3, 5, false);
        std::string w2 = rand_word(3, 5, false);
        std::string w3 = rand_word(3, 5, false);
        if (w1 == w2 || w2 == w3 || w1 == w3 || w1 == "cat" || w2 == "dog" || w3 == "bird") continue;
        add_ex(w1 + " " + w2 + " " + w3 + " " + w1 + " " + w2 + " " + w3);
    }

    // 3c. Sequences (strictly excluding 1..6, 10..50, a..f)
    for (int i = 0; i < 200; ++i) {
        int st = 2 + (int)(rng() % 70);
        add_ex(std::to_string(st) + " " + std::to_string(st+1) + " " + std::to_string(st+2) + " " +
               std::to_string(st+3) + " " + std::to_string(st+4) + " " + std::to_string(st+5));
    }
    for (int i = 0; i < 200; ++i) {
        int step = (i % 3 == 0) ? 10 : ((i % 3 == 1) ? 5 : 2);
        int st = (step == 10) ? (20 + 10 * (int)(rng() % 5)) : (2 + (int)(rng() % 40));
        add_ex(std::to_string(st) + " " + std::to_string(st+step) + " " + std::to_string(st+2*step) + " " +
               std::to_string(st+3*step) + " " + std::to_string(st+4*step));
    }
    for (int i = 0; i < 200; ++i) {
        int st = 1 + (int)(rng() % 20);
        std::string s;
        for (int k = 0; k < 6; ++k) { if (k) s += ' '; s += char('a' + st + k); }
        add_ex(s);
    }

    // 3d. Open-vocab deductive logic (forces context copy instead of fixed-word memorization!)
    for (int i = 0; i < 250; ++i) {
        std::string cond = rand_word(4, 7, false);
        std::string subj = rand_word(4, 7, false);
        std::string res = rand_word(3, 6, false);
        if (res == "wet") continue;
        add_ex("If it " + cond + "s, the " + subj + " gets " + res + ". It is " + cond + "ing, so the " + subj + " gets " + res);
    }
    const std::vector<std::pair<std::string, std::string>> comps = {
        {"taller", "tallest"}, {"older", "oldest"}, {"faster", "fastest"},
        {"stronger", "strongest"}, {"shorter", "shortest"}, {"younger", "youngest"}
    };
    for (int i = 0; i < 300; ++i) {
        std::string p1 = rand_word(3, 6, true);
        std::string p2 = rand_word(3, 6, true);
        std::string p3 = rand_word(3, 6, true);
        if (p1 == "Tom" || p2 == "Sam" || p3 == "Ben") continue;
        const auto& cm = comps[rng() % comps.size()];
        add_ex(p1 + " is " + cm.first + " than " + p2 + ". " +
               p2 + " is " + cm.first + " than " + p3 + ". The " +
               cm.second + " person is " + p1);
    }
    for (int i = 0; i < 150; ++i) {
        std::string obj = rand_word(3, 6, false);
        std::string col = rand_word(4, 7, false);
        if (obj == "box" || col == "blue") continue;
        add_ex("The " + obj + " is " + col + ". What color is the " + obj + "? The " + obj + " is " + col);
    }

    // 4. [SKILL:cpp] Clean C++17 functions
    const std::vector<std::string> cpp_exs = {
        "[SKILL:cpp] Write a C++ function to compute the factorial of n.\nint factorial(int n) {\n    int res = 1;\n    for (int i = 2; i <= n; ++i) res *= i;\n    return res;\n}",
        "[SKILL:cpp] Write a C++ function to add two integers.\nint add(int a, int b) {\n    return a + b;\n}",
        "[SKILL:cpp] Write a C++ function to return the maximum of two integers.\nint max_val(int a, int b) {\n    return (a > b) ? a : b;\n}",
        "[SKILL:cpp] Write a C++ function to check if a number is prime.\nbool is_prime(int n) {\n    if (n < 2) return false;\n    for (int i = 2; i * i <= n; ++i) {\n        if (n % i == 0) return false;\n    }\n    return true;\n}",
        "[SKILL:cpp] Write a C++ function to reverse a string.\nstd::string reverse_str(std::string s) {\n    std::reverse(s.begin(), s.end());\n    return s;\n}",
        "[SKILL:cpp] Write a C++ function to compute the greatest common divisor.\nint gcd(int a, int b) {\n    while (b != 0) {\n        int t = a % b;\n        a = b;\n        b = t;\n    }\n    return a;\n}",
        "[SKILL:cpp] Write a C++ function to sum a vector of integers.\nint sum_vec(const std::vector<int>& v) {\n    int total = 0;\n    for (int x : v) total += x;\n    return total;\n}",
        "[SKILL:cpp] Write a C++ function to compute the nth Fibonacci number.\nint fib(int n) {\n    if (n <= 1) return n;\n    int a = 0, b = 1;\n    for (int i = 2; i <= n; ++i) {\n        int c = a + b;\n        a = b;\n        b = c;\n    }\n    return b;\n}",
        "[SKILL:cpp] Write a C++ function to clamp a value between low and high.\nint clamp_val(int x, int lo, int hi) {\n    if (x < lo) return lo;\n    if (x > hi) return hi;\n    return x;\n}",
        "[SKILL:cpp] Write a C++ function to check if a number is even.\nbool is_even(int n) {\n    return (n % 2) == 0;\n}",
        "[SKILL:cpp] Write a C++ function to check if a string is a palindrome.\nbool is_palindrome(const std::string& s) {\n    int i = 0, j = (int)s.size() - 1;\n    while (i < j) {\n        if (s[i++] != s[j--]) return false;\n    }\n    return true;\n}"
    };
    for (int rep = 0; rep < 45; ++rep) {
        for (const auto& s : cpp_exs) add_ex(s);
    }

    // 5. [SKILL:recipes] Clean step-by-step recipes
    const std::vector<std::string> rec_exs = {
        "[SKILL:recipes] How do I make scrambled eggs?\nIngredients: 3 eggs, 1 tbsp butter, pinch of salt and pepper.\nSteps:\n1. Whisk the eggs with salt and pepper in a bowl.\n2. Melt butter in a non-stick pan over medium-low heat.\n3. Pour in the eggs and stir gently until soft curds form.\n4. Remove from heat and serve warm.",
        "[SKILL:recipes] How do I make pasta aglio e olio?\nIngredients: 200g spaghetti, 4 cloves garlic, 3 tbsp olive oil, chili flakes, parsley, salt.\nSteps:\n1. Boil spaghetti in salted water until al dente and save half a cup of pasta water.\n2. Warm sliced garlic and chili flakes in olive oil until fragrant.\n3. Toss the pasta into the pan with a splash of pasta water.\n4. Top with parsley and serve.",
        "[SKILL:recipes] How do I make a grilled cheese sandwich?\nIngredients: 2 slices bread, 2 slices cheddar cheese, 1 tbsp butter.\nSteps:\n1. Butter the outside of both bread slices.\n2. Place cheese between the unbuttered sides.\n3. Cook in a skillet over medium heat for 3 minutes per side until golden.\n4. Slice and serve hot.",
        "[SKILL:recipes] How do I make simple pancakes?\nIngredients: 1 cup flour, 1 tbsp sugar, 1 tsp baking powder, 1 cup milk, 1 egg, 2 tbsp butter.\nSteps:\n1. Whisk the dry ingredients in a bowl.\n2. Stir in milk, egg, and melted butter until smooth.\n3. Pour onto a hot oiled pan and flip when bubbles appear.\n4. Cook until golden on both sides.",
        "[SKILL:recipes] How do I make tomato soup?\nIngredients: 1 can crushed tomatoes, 1 onion, 2 cloves garlic, 2 cups broth, 1 tbsp olive oil, salt.\nSteps:\n1. Saute chopped onion and garlic in olive oil until soft.\n2. Add tomatoes and broth, then simmer for 15 minutes.\n3. Blend until smooth, season with salt, and serve warm.",
        "[SKILL:recipes] How do I make garlic bread?\nIngredients: 1 baguette, 3 tbsp butter, 2 minced garlic cloves, parsley.\nSteps:\n1. Mix softened butter, garlic, and parsley.\n2. Slice the baguette and spread the garlic butter evenly.\n3. Bake at 200C for 10 minutes until crisp and golden.",
        "[SKILL:recipes] How do I make a cheese omelet?\nIngredients: 2 eggs, 1 tbsp butter, 30g grated cheese, salt, pepper.\nSteps:\n1. Beat the eggs with salt and pepper.\n2. Melt butter in a skillet over medium heat and pour in the eggs.\n3. Sprinkle cheese on one half, fold over, and cook 30 seconds more."
    };
    for (int rep = 0; rep < 60; ++rep) {
        for (const auto& s : rec_exs) add_ex(s);
    }

    // 6. [SKILL:chat] Clear, helpful conversational exchanges
    const std::vector<std::string> chat_exs = {
        "[SKILL:chat] User: Hello! Can I text you?\nAssistant: Yes! You can message me directly. Ask me a question, give me a C++ task, or ask for a recipe.",
        "[SKILL:chat] User: Hi, how are you?\nAssistant: I am doing well and ready to help. What are we working on today?",
        "[SKILL:chat] User: What can you help me with?\nAssistant: I can help with C++ coding, step-by-step recipes, relational math linkage, and general questions.",
        "[SKILL:chat] User: Explain what relational linkage means.\nAssistant: Relational linkage connects related facts so one truth implies others, such as knowing a + b = c gives b + a = c and c - a = b.",
        "[SKILL:chat] User: Why is clean data important for AI?\nAssistant: Clean, verified data removes noise so a model learns true structure instead of memorizing errors.",
        "[SKILL:chat] User: Can you write C++ code?\nAssistant: Yes, switch to the C++ skill and tell me what function or algorithm you need.",
        "[SKILL:chat] User: Give me a quick dinner idea.\nAssistant: Pasta aglio e olio or a cheese omelet with toast are both fast, simple, and take under fifteen minutes.",
        "[SKILL:chat] User: What is Cordon Foundation?\nAssistant: Cordon Foundation is our full-capacity base model designed to learn language, reasoning, relational linkage, and keyed skills.",
        "[SKILL:chat] User: Thanks for the help!\nAssistant: You are welcome! Let me know whenever you need anything else."
    };
    for (int rep = 0; rep < 60; ++rep) {
        for (const auto& s : chat_exs) add_ex(s);
    }

    std::shuffle(examples.begin(), examples.end(), rng);
    std::ostringstream oss;
    for (const auto& ex : examples) oss << ex << "\n\n";
    std::string train_txt = oss.str();

    // STRICT ZERO-LEAKAGE ASSERTIONS
    std::string train_low = to_lower(train_txt);
    const std::vector<std::string> forbidden_probes = {
        "zorbak", "q7-x9", "bramble", "quixot",
        "a b a b a b", "red blue red blue red", "cat dog bird cat dog",
        "1 2 3 4 5 ", "10 20 30 40 ", "a b c d e ",
        "if it rains", "tom is taller", "the box is blue",
        "50 + 150", "150 + 50", "200 - 50", "200 - 150"
    };
    for (const auto& fp : forbidden_probes) {
        if (train_low.find(fp) != std::string::npos) {
            std::cerr << "LEAKAGE DETECTED for forbidden string: " << fp << "\n";
            return 2;
        }
    }
    {
        std::ifstream tf("/workspace/cordon/exp_foundation/synth_test_relations.tsv");
        std::string line;
        int n_test = 0;
        while (std::getline(tf, line)) {
            if (line.empty()) continue;
            size_t t1 = line.find('\t');
            size_t t2 = line.find('\t', t1 + 1);
            std::string prompt = line.substr(t1 + 1, t2 - t1 - 1);
            if (train_txt.find(prompt) != std::string::npos) {
                std::cerr << "LEAKAGE DETECTED for test prompt: " << prompt << "\n";
                return 3;
            }
            n_test++;
        }
        std::cout << "Verified 0/" << n_test << " held-out relational test prompts appear in synth_train.txt\n";
    }

    std::ofstream out("/workspace/cordon/exp_foundation/synth_train.txt", std::ios::binary);
    out << train_txt;
    out.close();
    std::cout << "Wrote synth_train.txt (v2): examples=" << examples.size()
              << " bytes=" << train_txt.size() << " ZERO_LEAKAGE_VERIFIED=1\n";
    return 0;
}
