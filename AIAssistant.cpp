#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <cctype>
using namespace std;

struct Flashcard {
    string front;
    string back;
};

struct QuizQuestion {
    string prompt;
    string correct;
    vector<string> choices;
};

string normalizeWhitespace(const string &s) {
    string out;
    bool space = false;
    for (char ch : s) {
        unsigned char c = (unsigned char)ch;
        if (isspace(c)) {
            if (!space) out.push_back(' ');
            space = true;
        } else {
            out.push_back(ch);
            space = false;
        }
    }
    if (!out.empty() && out.back()==' ') out.pop_back();
    return out;
}

vector<string> splitSentences(const string &text) {
    vector<string> sents;
    string cur;
    for (char ch : text) {
        cur.push_back(ch);
        if (ch=='.' || ch=='!' || ch=='?') {
            string ns = normalizeWhitespace(cur);
            if (!ns.empty()) sents.push_back(ns);
            cur.clear();
        }
    }
    if (!cur.empty()) {
        string ns = normalizeWhitespace(cur);
        if (!ns.empty()) sents.push_back(ns);
    }
    return sents;
}

vector<string> tokenize(const string &text) {
    vector<string> toks;
    string cur;
    for (char ch : text) {
        unsigned char c = (unsigned char)ch;
        if (isalpha(c)) {
            cur.push_back((char)tolower(c));
        } else {
            if (!cur.empty()) { toks.push_back(cur); cur.clear(); }
        }
    }
    if (!cur.empty()) toks.push_back(cur);
    return toks;
}

vector<string> summarize(const string &text, int maxSent=5) {
    auto sents = splitSentences(text);
    unordered_map<string,int> freq;
    for (auto &tok : tokenize(text)) freq[tok]++;
    vector<pair<double,string>> scores;
    for (auto &s : sents) {
        auto ws = tokenize(s);
        double sc = 0;
        for (auto &w : ws) sc += freq[w];
        if (!ws.empty()) sc /= sqrt((double)ws.size());
        scores.push_back({sc,s});
    }
    sort(scores.begin(),scores.end(),[](auto &a,auto &b){return a.first>b.first;});
    set<string> chosen;
    for (int i=0;i<maxSent && i<(int)scores.size();i++) chosen.insert(scores[i].second);
    vector<string> out;
    for (auto &s : sents) if (chosen.count(s)) out.push_back(s);
    return out;
}

vector<string> extractKeywords(const string &text,int topk=15) {
    unordered_map<string,int> freq;
    for (auto &w:tokenize(text)) if (w.size()>=4) freq[w]++;
    vector<pair<int,string>> arr;
    for (auto &kv:freq) arr.push_back({kv.second,kv.first});
    sort(arr.begin(),arr.end(),[](auto &a,auto &b){return a.first>b.first;});
    vector<string> out;
    for (int i=0;i<topk && i<(int)arr.size();i++) out.push_back(arr[i].second);
    return out;
}

vector<Flashcard> makeFlashcards(const string &text,const vector<string> &keywords) {
    vector<string> sents = splitSentences(text);
    vector<Flashcard> cards;
    set<string> used;
    for (auto &kw:keywords) {
        for (auto &s:sents) {
            string lower = s;
            string k = kw;
            transform(lower.begin(),lower.end(),lower.begin(),::tolower);
            transform(k.begin(),k.end(),k.begin(),::tolower);
            if (lower.find(k)!=string::npos && !used.count(kw)) {
                cards.push_back({kw,s});
                used.insert(kw);
                break;
            }
        }
    }
    return cards;
}

vector<QuizQuestion> makeQuiz(const string &text,const vector<string> &keywords,int numQ=8) {
    vector<string> sents = splitSentences(text);
    vector<QuizQuestion> qs;
    for (auto &s:sents) {
        for (auto &kw:keywords) {
            string lower = s;
            string k = kw;
            transform(lower.begin(),lower.end(),lower.begin(),::tolower);
            transform(k.begin(),k.end(),k.begin(),::tolower);
            if (lower.find(k)!=string::npos) {
                string prompt = s;
                size_t pos = prompt.find(kw);
                if (pos!=string::npos) prompt.replace(pos,kw.size(),"_____");
                vector<string> ch;
                ch.push_back(kw);
                for (auto &d:keywords) if (d!=kw && (int)ch.size()<4) ch.push_back(d);
                qs.push_back({prompt,kw,ch});
                if ((int)qs.size()>=numQ) return qs;
                break;
            }
        }
    }
    return qs;
}

int main() {
    string demo = "Machine learning is a subset of Artificial Intelligence that focuses on building systems that learn from data. Supervised learning uses labeled examples to map inputs to outputs, including algorithms like Linear Regression, Logistic Regression, and Support Vector Machines. Unsupervised learning discovers hidden structure without labels; common techniques include K-Means clustering and Principal Component Analysis. Neural networks, especially deep learning architectures, can approximate complex functions and have achieved state-of-the-art results in computer vision and natural language processing. Overfitting occurs when a model memorizes training data; regularization, dropout, and cross-validation help improve generalization.";
    auto summary = summarize(demo,5);
    auto keywords = extractKeywords(demo,15);
    auto cards = makeFlashcards(demo,keywords);
    auto quiz = makeQuiz(demo,keywords,5);

    cout << "Summary:\n";
    for (auto &s:summary) cout << "- " << s << "\n";

    cout << "\nFlashcards:\n";
    for (auto &c:cards) cout << c.front << " : " << c.back << "\n";

    cout << "\nQuiz:\n";
    for (auto &q:quiz) {
        cout << q.prompt << "\nChoices: ";
        for (auto &c:q.choices) cout << c << " ";
        cout << "\nCorrect: " << q.correct << "\n\n";
    }
}