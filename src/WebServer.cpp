#include <cstdlib>
#include <iostream>
#include <sstream>
#include "../include/WebServer.h"
#include "../include/Experiment.h"

#ifdef _WIN32
#include <winsock2.h>
typedef int socklen_type;
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
typedef int SOCKET;
#define INVALID_SOCKET (-1)
#define closesocket close
#endif

// Reads one value from "a=1&b=2" and decodes it
static string value(const string& query, const string& key) {
    string all = "&" + query;
    size_t start = all.find("&" + key + "=");
    if (start == string::npos) return "";
    start += key.size() + 2;
    size_t end = all.find('&', start);
    string raw = all.substr(start, end == string::npos ? end : end - start), out;
    for (size_t i = 0; i < raw.size(); i++) {
        if (raw[i] == '+') out += ' ';
        else if (raw[i] == '%' && i + 2 < raw.size()) {
            char c = static_cast<char>(strtol(raw.substr(i + 1, 2).c_str(), 0, 16));
            if (c != '\n' && c != '\r') out += c;
            i += 2;
        } else out += raw[i];
    }
    return out;
}

static string safe(const string& s) {          // stop input being read as HTML
    string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '<') out += "&lt;";
        else if (s[i] == '>') out += "&gt;";
        else if (s[i] == '&') out += "&amp;";
        else if (s[i] == '"') out += "&quot;";
        else out += s[i];
    }
    return out;
}

static bool positive(const string& text, double& number) {
    istringstream in(text);
    char extra;
    return (in >> number) && !(in >> extra) && number > 0;
}

static const char* name(char label) {
    return label == 'M' ? "Malignant" : "Benign";
}

static string resultPage(const BreastCancerSample& s, const Dataset& data,
                         VerificationManager& manager);

static string classifyPage(const string& q, const Dataset& data,
                           VerificationManager& manager) {
    string id = value(q, "id");
    double r, t, p;
    if (id.empty() || id.find_first_of(", \t") != string::npos
            || !positive(value(q, "r"), r) || !positive(value(q, "t"), t)
            || !positive(value(q, "p"), p))
        return "<p class=\"notice\">Invalid input: use an ID without spaces or commas and enter positive numbers.</p>";

    return resultPage(BreastCancerSample(id, r, t, p, '?'), data, manager);
}

static string resultPage(const BreastCancerSample& s, const Dataset& data,
                         VerificationManager& manager) {
    KNNClassifier knn;
    Result res = knn.classify(s, data);
    ostringstream out;
    out << "<section class=\"panel result-panel\"><div class=\"section-heading\">"
        << "<div><p class=\"eyebrow\">Classification result</p><h2>Sample "
        << safe(s.getID()) << "</h2></div><span class=\"badge "
        << (res.label == 'M' ? "badge-danger" : "badge-success") << "\">"
        << (res.label == 'M' ? "Malignant" : "Benign") << "</span></div>"
        << "<p class=\"muted\">Nearest-neighbour vote: " << res.benignVotes
        << " benign and " << res.malignantVotes << " malignant.</p>";
    if (res.disagreement || res.distant)
        out << "<div class=\"notice\"><strong>Review recommended</strong><br>"
            << (res.disagreement ? "The nearest neighbours disagree. " : "")
            << (res.distant ? "This sample is far from the reference data." : "")
            << "</div>";
    out << "<h3>Nearest neighbours</h3><div class=\"table-wrap\"><table>"
        << "<thead><tr><th>Neighbour</th><th>Radius</th>"
        << "<th>Texture</th><th>Perimeter</th><th>Label</th><th>Distance</th></tr></thead><tbody>";
    for (size_t i = 0; i < res.neighbours.size(); i++) {
        const BreastCancerSample& n = data.get(res.neighbours[i].index);
        out << "<tr><td>" << safe(n.getID()) << "</td><td>" << n.getRadius()
            << "</td><td>" << n.getTexture() << "</td><td>" << n.getPerimeter()
            << "</td><td>" << n.getLabel() << "</td><td>"
            << res.neighbours[i].distance << "</td></tr>";
    }
    out << "</tbody></table></div>"
        << (manager.addPending(s, res.label)
            ? "<p class=\"notice notice-success\">Saved for verification.</p>"
            : "<p class=\"notice\">Not added to pending (ID already used or a test sample).</p>")
        << "</section>";
    return out.str();
}

static string homePage(const Dataset& data, const Dataset& pool,
                       const VerificationManager& manager) {
    ostringstream out;
    int available = 0;
    for (int i = 0; i < pool.size(); i++) {
        string id = pool.get(i).getID();
        if (data.find(id) < 0 && manager.getPending().find(id) < 0) ++available;
    }
    out << "<div class=\"stats-grid\">"
        << "<div class=\"stat-card\"><span>Reference samples</span><strong>" << data.size()
        << "</strong></div><div class=\"stat-card\"><span>Pool available</span><strong>"
        << available << "</strong></div><div class=\"stat-card\"><span>Awaiting verification</span><strong>"
        << manager.getPending().size() << "</strong></div></div>"
        << "<section class=\"panel\"><div class=\"section-heading\"><div>"
        << "<p class=\"eyebrow\">New analysis</p><h2>Classify a sample</h2></div>"
        << "<span class=\"step\">01</span></div><p class=\"muted\">Enter the sample ID and its mean measurements.</p>"
        << "<form action=/classify class=\"form-grid\">"
        << "<label>Sample ID<input name=id placeholder=\"e.g. sample-001\" required></label>"
        << "<label>Mean radius<input type=number name=r min=0.000001 step=any placeholder=\"e.g. 14.2\" required></label>"
        << "<label>Mean texture<input type=number name=t min=0.000001 step=any placeholder=\"e.g. 19.3\" required></label>"
        << "<label>Mean perimeter<input type=number name=p min=0.000001 step=any placeholder=\"e.g. 92.1\" required></label>"
        << "<button class=\"button button-primary\">Run classification <span aria-hidden=\"true\">&rarr;</span></button></form></section>"
        << "<section class=\"panel\"><div class=\"section-heading\"><div>"
        << "<p class=\"eyebrow\">Explore the dataset</p><h2>Expansion pool</h2></div>"
        << "<span class=\"step\">02</span></div><p class=\"muted\">Classify an available sample from the expansion pool.</p>";
    string options;
    for (int i = 0; i < pool.size(); i++) {
        string id = pool.get(i).getID();
        if (data.find(id) < 0 && manager.getPending().find(id) < 0)
            options += "<option>" + safe(id) + "</option>";
    }
    if (options.empty()) out << "<p class=\"notice\">No unused samples are available.</p>";
    else out << "<form action=/pool class=\"inline-form\"><label for=pool-id>Sample</label>"
             << "<select id=pool-id name=id>" << options
             << "</select><button class=\"button button-secondary\">Classify sample <span aria-hidden=\"true\">&rarr;</span></button></form>";

    out << "</section><section class=\"panel\"><div class=\"section-heading\"><div>"
        << "<p class=\"eyebrow\">Quality control</p><h2>Pending verification</h2></div>"
        << "<span class=\"step\">03</span></div>";
    const Dataset& waiting = manager.getPending();
    if (waiting.size() == 0) out << "<p class=\"empty-state\">You're all caught up. No samples are waiting.</p>";
    for (int i = 0; i < waiting.size(); i++) {
        string id = safe(waiting.get(i).getID());
        out << "<form action=/verify class=\"verify-row\"><input type=hidden name=id value=\"" << id << "\">"
            << "<div><strong>" << id << "</strong><span class=\"muted\">Predicted "
            << name(waiting.get(i).getLabel()) << "</span></div>";
        int j = pool.find(waiting.get(i).getID());
        if (j >= 0)                                  // label is already on record
            out << "<span class=\"muted\">Recorded label: " << name(pool.get(j).getLabel()) << "</span>";
        else
            out << "<label>Verified label<select name=label required><option value=''>Choose label"
                << "</option><option value=B>Benign</option><option value=M>Malignant</option></select></label>"
                << "<label>Verified by<input name=source placeholder=\"Name or source\" required></label>";
        out << "<button class=\"button button-secondary\">Add to reference</button></form>";
    }
    out << "</section><div class=\"tools-grid\"><a class=\"tool-card\" href=/data>"
        << "<span class=\"eyebrow\">Dataset</span><strong>Browse reference data</strong>"
        << "<span class=\"muted\">View all labeled samples &rarr;</span></a>"
        << "<a class=\"tool-card\" href=/experiments><span class=\"eyebrow\">Evaluation</span>"
        << "<strong>Run experiments</strong><span class=\"muted\">Review classifier performance &rarr;</span></a>"
        << "</div><p class=\"server-action\"><a href=/stop>Stop local server</a></p>";
    return out.str();
}

static string dataPage(const Dataset& data) {
    ostringstream out;
    out << "<section class=\"panel\"><div class=\"section-heading\"><div>"
        << "<p class=\"eyebrow\">Labeled dataset</p><h2>Reference data</h2></div>"
        << "<span class=\"badge\">" << data.size() << " samples</span></div>"
        << "<div class=\"table-wrap\"><table><thead><tr><th>ID</th><th>Radius</th>"
        << "<th>Texture</th><th>Perimeter</th><th>Label</th></tr></thead><tbody>";
    for (int i = 0; i < data.size(); i++) {
        const BreastCancerSample& s = data.get(i);
        out << "<tr><td>" << safe(s.getID()) << "</td><td>" << s.getRadius()
            << "</td><td>" << s.getTexture() << "</td><td>" << s.getPerimeter()
            << "</td><td><span class=\"badge "
            << (s.getLabel() == 'M' ? "badge-danger" : "badge-success") << "\">"
            << name(s.getLabel()) << "</span></td></tr>";
    }
    out << "</tbody></table></div></section>";
    return out.str();
}

// Runs the console experiments and captures their text for the page
static string experimentPage() {
    ostringstream text;
    streambuf* old = cout.rdbuf(text.rdbuf());
    bool ok = runExperiments();
    cout.rdbuf(old);
    return ok ? "<section class=\"panel\"><p class=\"eyebrow\">Evaluation</p>"
                    "<h2>Experiments</h2><pre>" + safe(text.str()) + "</pre></section>"
              : "<p class=\"notice\">Could not read the data files.</p>";
}

bool runWebServer(Dataset& data, VerificationManager& manager) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
#endif
    Dataset pool;
    if (!pool.load("data/expansion_pool.csv")) return false;
    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) return false;
    sockaddr_in address = sockaddr_in();
    address.sin_family = AF_INET;
    address.sin_port = htons(8080);
    address.sin_addr.s_addr = inet_addr("127.0.0.1");   // this computer only
    if (bind(server, (sockaddr*)&address, sizeof(address)) != 0
            || listen(server, 10) != 0) {
        closesocket(server);
        return false;
    }
    cout << "Open http://localhost:8080 in your browser.\n"
         << "Click \"Stop server\" on the page to return to this menu.\n";

    bool running = true;
    while (running) {
        SOCKET client = accept(server, 0, 0);
        if (client == INVALID_SOCKET) continue;
#ifdef _WIN32
        DWORD wait = 2000;
#else
        timeval wait = {2, 0};
#endif
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char*)&wait, sizeof(wait));
        char buffer[4096];
        int n = recv(client, buffer, sizeof(buffer), 0);
        if (n > 0) {
            istringstream request(string(buffer, n));
            string method, target;
            request >> method >> target;
            size_t mark = target.find('?');
            string path = target.substr(0, mark);
            string q = mark == string::npos ? "" : target.substr(mark + 1);
            string body;

            if (path == "/classify")
                body = classifyPage(q, data, manager);
            else if (path == "/pool") {
                int j = pool.find(value(q, "id"));
                if (j < 0) body = "<p class=\"notice\">ID not found.</p>";
                else {
                    BreastCancerSample sample = pool.get(j);
                    sample.setLabel('?');            // hide the true label
                    body = resultPage(sample, data, manager);
                }
            } else if (path == "/data")
                body = dataPage(data);
            else if (path == "/experiments")
                body = experimentPage();
            else if (path == "/verify") {
                string id = value(q, "id"), label = value(q, "label");
                string source = value(q, "source");
                int j = pool.find(id);
                if (j >= 0) {
                    label = string(1, pool.get(j).getLabel());
                    source = "expansion_pool record";
                }
                bool ok = !label.empty() && manager.verify(id, label[0], source);
                body = string(ok ? "<p class=\"notice notice-success\">Added to reference data.</p>"
                                 : "<p class=\"notice\">Not added.</p>");
            } else if (path == "/stop") {
                body = "<p class=\"notice notice-success\">Server stopped. You can close this tab.</p>";
                running = false;
            } else body = homePage(data, pool, manager);

            const char* styles = R"CSS(
*{box-sizing:border-box}body{margin:0;background:#100b0e;color:#f6edf0;font:15px/1.6 "Segoe UI",Arial,sans-serif}
a{color:#e5a9bb;text-decoration:none}a:hover{color:#fff}
.topbar{border-bottom:1px solid #34232b;background:#150e12}.topbar-inner{max-width:1120px;margin:auto;padding:17px 24px;display:flex;align-items:center;justify-content:space-between;gap:20px}
.brand{display:flex;align-items:center;gap:12px;color:#fff;font-weight:700;letter-spacing:.01em}.brand-mark{width:38px;height:38px;border-radius:12px;background:#781d3a;display:grid;place-items:center;color:#fff;font-size:13px;letter-spacing:.06em}
.nav{display:flex;gap:22px;font-size:13px}.nav a{color:#c8b7bd}.nav a:hover{color:#fff}
.shell{width:min(100% - 40px,1040px);margin:38px auto 64px}.hero{padding:28px 30px;border:1px solid #592037;border-radius:18px;background:radial-gradient(ellipse at 85% 0%,#572036 0,transparent 52%),linear-gradient(120deg,#24121a,#171014 75%);margin-bottom:22px}
.eyebrow{margin:0 0 5px;color:#d77d99;text-transform:uppercase;letter-spacing:.13em;font-size:10px;font-weight:700}.hero h1{font-size:clamp(25px,4vw,36px);line-height:1.2;margin:0 0 8px;letter-spacing:-.03em}.hero p{margin:0;color:#c7b8be}.disclaimer{font-size:12px!important;margin-top:14px!important;color:#a9949d!important}
.stats-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:13px;margin:0 0 20px}.stat-card,.panel,.tool-card{background:#1a1216;border:1px solid #35252c;border-radius:14px}.stat-card{padding:15px 19px;display:flex;align-items:center;justify-content:space-between;gap:12px}.stat-card span{color:#bcaab1;font-size:13px}.stat-card strong{font-size:24px;color:#f7dce5}
.panel{padding:23px;margin-bottom:16px}.section-heading{display:flex;align-items:center;justify-content:space-between;gap:14px;margin-bottom:7px}.section-heading h2{margin:0;font-size:20px;letter-spacing:-.02em}.step{color:#765464;font-size:19px;font-weight:700}.muted{color:#aa9aa1;font-size:13px}.panel>.muted{margin:6px 0 18px}
.form-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));align-items:end;gap:13px}.form-grid label,.verify-row label{display:grid;gap:6px;color:#cbbac1;font-size:12px;font-weight:600}
input,select{width:100%;min-width:0;border:1px solid #49343e;border-radius:8px;background:#100c0f;color:#f8edf1;padding:10px 11px;font:inherit;outline:none}
input:focus,select:focus{border-color:#c55275;box-shadow:0 0 0 3px #8f315028}input::placeholder{color:#75646c}
.button{border:0;border-radius:8px;padding:11px 15px;font:600 13px "Segoe UI",Arial,sans-serif;cursor:pointer;white-space:nowrap;transition:transform .15s,background .15s}.button:hover{transform:translateY(-1px)}.button-primary{background:#a62e52;color:#fff}.button-primary:hover{background:#bd3b61}.button-secondary{background:#3a1c29;border:1px solid #6c2b43;color:#f2dce4}.button-secondary:hover{background:#512337}
.inline-form{display:flex;align-items:center;gap:12px;max-width:500px}.inline-form label{color:#cbbac1;font-size:12px;font-weight:600}.inline-form select{flex:1}
.empty-state,.notice{border:1px solid #4a333d;border-radius:9px;padding:13px 15px;background:#21171c;color:#cbb9c0;font-size:13px}.notice{margin:14px 0 0}.notice-success{border-color:#31513d;background:#17241b;color:#b9dfc2}
.verify-row{display:flex;align-items:end;flex-wrap:wrap;gap:12px;padding:15px 0;border-top:1px solid #34252c}.verify-row>div{display:grid;gap:3px;min-width:145px;margin-right:auto}.verify-row>label{min-width:150px;flex:1}
.tools-grid{display:grid;grid-template-columns:1fr 1fr;gap:14px}.tool-card{padding:18px;display:grid;gap:4px;transition:border-color .15s,transform .15s}.tool-card:hover{border-color:#8e3552;transform:translateY(-2px)}.tool-card strong{color:#f5e9ed;font-size:16px}.server-action{text-align:right;font-size:12px;margin:20px 2px}.server-action a{color:#98848d}
.result-panel h3{margin:24px 0 10px}.badge{display:inline-flex;align-items:center;white-space:nowrap;padding:5px 10px;border-radius:999px;background:#39202b;color:#e8c1cf;font-size:11px;font-weight:700}.badge-success{background:#1d3828;color:#a9dfb9}.badge-danger{background:#4b202a;color:#ffb5c3}
.table-wrap{overflow-x:auto;border:1px solid #382831;border-radius:9px}table{width:100%;border-collapse:collapse;white-space:nowrap;font-size:13px}th,td{text-align:left;padding:11px 13px;border-bottom:1px solid #32242b}th{background:#24171e;color:#d5c1c9;font-size:11px;text-transform:uppercase;letter-spacing:.07em}td{color:#ded1d6}tbody tr:last-child td{border-bottom:0}tbody tr:hover{background:#21171c}
pre{white-space:pre-wrap;overflow-wrap:anywhere;padding:17px;border-radius:9px;background:#100c0f;border:1px solid #382831;color:#ddd0d5;font-size:13px}.back-link{display:inline-block;margin:0 0 18px;font-size:13px}
@media(max-width:760px){.shell{width:min(100% - 28px,620px);margin-top:22px}.form-grid{grid-template-columns:repeat(2,minmax(0,1fr))}.form-grid .button{grid-column:span 2}.topbar-inner{padding:14px}.nav{gap:12px}.panel{padding:18px}}
@media(max-width:480px){.topbar-inner{align-items:flex-start;flex-direction:column;gap:9px}.nav{width:100%;justify-content:space-between}.stats-grid{grid-template-columns:1fr}.stat-card{padding:11px 15px}.form-grid{grid-template-columns:1fr}.form-grid .button{grid-column:auto}.inline-form{align-items:stretch;flex-direction:column}.tools-grid{grid-template-columns:1fr}.verify-row{align-items:stretch;flex-direction:column}.verify-row>div{margin:0}.hero{padding:22px}.section-heading h2{font-size:18px}}
)CSS";
            string page = "<!doctype html><html lang=\"en\"><head><meta charset=\"utf-8\">"
                "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
                "<title>Breast Cancer Classification</title><style>" + string(styles)
                + "</style></head><body><header class=\"topbar\"><div class=\"topbar-inner\">"
                "<a class=\"brand\" href=\"/\"><span class=\"brand-mark\">BC</span>"
                "<span>Breast Cancer Classification</span></a><nav class=\"nav\">"
                "<a href=\"/\">Dashboard</a><a href=\"/data\">Reference data</a>"
                "<a href=\"/experiments\">Experiments</a></nav></div></header>"
                "<main class=\"shell\"><section class=\"hero\"><p class=\"eyebrow\">Local research tool</p>"
                "<h1>Breast Cancer Classification</h1><p>Explore sample data and review KNN predictions.</p>"
                "<p class=\"disclaimer\">Educational use only. This tool is not a diagnosis and must not replace professional medical advice.</p>"
                "</section>" + (path == "/" ? "" : "<a class=\"back-link\" href=\"/\">&larr; Back to dashboard</a>")
                + body + "</main></body></html>";
            ostringstream response;
            response << "HTTP/1.1 200 OK\r\nContent-Type: text/html\r\n"
                     << "Content-Length: " << page.size()
                     << "\r\nConnection: close\r\n\r\n" << page;
            string text = response.str();
            send(client, text.c_str(), static_cast<int>(text.size()), 0);
        }
        closesocket(client);
    }
    closesocket(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return true;
}
