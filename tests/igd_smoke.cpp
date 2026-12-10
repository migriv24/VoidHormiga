// reach/igd: UPnP IGD control as text (R6). Written first, as the exact check a Void Fruta fly's code had
// to pass (2026-12-07); kept as its test. Pure text: no sockets.
#include "reach/igd.hpp"

#include <cstdio>
#include <string>

using namespace hormiga::reach::igd;
static int fails = 0;
static void ok(bool c, const char* what) {
    std::printf("%s %s\n", c ? "ok  " : "FAIL", what);
    if (!c) ++fails;
}

static const char* DESC_V1 = R"(<?xml version="1.0"?>
<root xmlns="urn:schemas-upnp-org:device-1-0">
 <specVersion><major>1</major><minor>0</minor></specVersion>
 <device>
  <deviceType>urn:schemas-upnp-org:device:InternetGatewayDevice:1</deviceType>
  <friendlyName>Test Gateway</friendlyName>
  <serviceList><service>
    <serviceType>urn:schemas-upnp-org:service:Layer3Forwarding:1</serviceType>
    <controlURL>/ctl/L3F</controlURL>
  </service></serviceList>
  <deviceList><device>
   <deviceType>urn:schemas-upnp-org:device:WANDevice:1</deviceType>
   <serviceList><service>
     <serviceType>urn:schemas-upnp-org:service:WANCommonInterfaceConfig:1</serviceType>
     <controlURL>/ctl/CmnIfCfg</controlURL>
   </service></serviceList>
   <deviceList><device>
    <deviceType>urn:schemas-upnp-org:device:WANConnectionDevice:1</deviceType>
    <serviceList><service>
      <serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>
      <serviceId>urn:upnp-org:serviceId:WANIPConn1</serviceId>
      <controlURL> /ctl/IPConn </controlURL>
      <eventSubURL>/evt/IPConn</eventSubURL>
    </service></serviceList>
   </device></deviceList>
  </device></deviceList>
 </device>
</root>)";

static const char* DESC_BASE = R"(<root><URLBase>http://192.168.0.1:5000/</URLBase><device><deviceList><device>
<serviceList>
<service><serviceType>urn:schemas-upnp-org:service:WANPPPConnection:1</serviceType><controlURL>upnp/control/PPP</controlURL></service>
<service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType><controlURL>upnp/control/WANIPConn1</controlURL></service>
<service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:2</serviceType><controlURL>upnp/control/WANIPConn2</controlURL></service>
</serviceList></device></deviceList></device></root>)";

static const char* DESC_PPP = R"(<root><device><serviceList><service>
<serviceType>urn:schemas-upnp-org:service:WANPPPConnection:1</serviceType>
<controlURL>http://10.1.1.1:80/ppp</controlURL></service></serviceList></device></root>)";

int main() {
    // ── SSDP ──
    const std::string ms = ssdp_search("urn:schemas-upnp-org:device:InternetGatewayDevice:1", 2);
    ok(ms ==
           "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 2\r\n"
           "ST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n\r\n",
       "ssdp_search: the exact M-SEARCH");

    SsdpReply r = parse_ssdp_reply(
        "HTTP/1.1 200 OK\r\nCACHE-CONTROL: max-age=120\r\nST: urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\n"
        "USN: uuid:1234::urn:schemas-upnp-org:device:InternetGatewayDevice:1\r\nEXT:\r\nSERVER: Linux UPnP/1.0 x/1\r\n"
        "LOCATION: http://192.168.0.1:49152/rootDesc.xml\r\n\r\n");
    ok(r.ok && r.location == "http://192.168.0.1:49152/rootDesc.xml", "a reply's LOCATION");
    ok(r.st == "urn:schemas-upnp-org:device:InternetGatewayDevice:1" && r.server == "Linux UPnP/1.0 x/1", "ST and SERVER");
    SsdpReply r2 = parse_ssdp_reply("HTTP/1.1 200 OK\nlocation:   http://10.0.0.138:1990/desc.xml  \nst: upnp:rootdevice\n\n");
    ok(r2.ok && r2.location == "http://10.0.0.138:1990/desc.xml", "headers in any case, bare LF, spaces trimmed");
    ok(!parse_ssdp_reply("NOTIFY * HTTP/1.1\r\nLOCATION: http://x/\r\n\r\n").ok, "a NOTIFY is not a search reply");
    ok(!parse_ssdp_reply("HTTP/1.1 200 OK\r\nST: x\r\n\r\n").ok, "no LOCATION: not ok");

    // ── URLs ──
    Url u;
    ok(parse_url("http://192.168.0.1:49152/rootDesc.xml", u) && u.host == "192.168.0.1" && u.port == 49152 &&
           u.path == "/rootDesc.xml",
       "parse_url: host, port, path");
    ok(parse_url("http://gateway/", u) && u.host == "gateway" && u.port == 80 && u.path == "/", "the default port is 80");
    ok(parse_url("http://[fe80::1]:5000/d.xml", u) && u.host == "fe80::1" && u.port == 5000, "an IPv6 literal, brackets removed");
    ok(parse_url("http://10.0.0.1:1900", u) && u.path == "/", "no path is /");
    ok(!parse_url("https://10.0.0.1/", u) && !parse_url("ftp://x/", u) && !parse_url("http://:80/", u) &&
           !parse_url("http://h:99999/", u),
       "only http, with a host and a port that fits");
    ok(!parse_url("http://10.0.0.1/ctl\r\nX-Evil: 1", u) && !parse_url("http://10.0.0.1/a b", u),
       "a URL with a line break or a space is refused (it would split the request)");
    {
        bool threw = false;
        try {
            parse_soap_reply("HTTP/1.1 200 OK\r\nServer: x");  // no blank line, no last newline
        } catch (...) {
            threw = true;
        }
        ok(!threw, "a reply cut off inside its headers is read, not thrown on");
    }

    // ── the device description ──
    Service s = find_wan_service(DESC_V1, "http://192.168.0.1:49152/rootDesc.xml");
    ok(s.ok && s.type == "urn:schemas-upnp-org:service:WANIPConnection:1", "finds WANIPConnection:1 nested two devices deep");
    ok(s.control_url == "http://192.168.0.1:49152/ctl/IPConn", "an absolute-path controlURL joins the location's host, trimmed");
    Service b = find_wan_service(DESC_BASE, "http://192.168.0.1:80/other/desc.xml");
    ok(b.ok && b.type == "urn:schemas-upnp-org:service:WANIPConnection:2", "prefers WANIPConnection:2");
    ok(b.control_url == "http://192.168.0.1:5000/upnp/control/WANIPConn2", "a relative controlURL joins URLBase");
    Service p = find_wan_service(DESC_PPP, "http://10.1.1.1:80/d.xml");
    ok(p.ok && p.type == "urn:schemas-upnp-org:service:WANPPPConnection:1" && p.control_url == "http://10.1.1.1:80/ppp",
       "PPP when it is all there is; an absolute controlURL as is");
    Service rel = find_wan_service(
        "<root><device><serviceList><service><serviceType>urn:schemas-upnp-org:service:WANIPConnection:1</serviceType>"
        "<controlURL>ctl</controlURL></service></serviceList></device></root>",
        "http://10.0.0.1:2000/dir/desc.xml");
    ok(rel.ok && rel.control_url == "http://10.0.0.1:2000/dir/ctl", "relative without URLBase: against the location's directory");
    ok(!find_wan_service("<root><device></device></root>", "http://10.0.0.1/").ok, "no WAN service: not ok");
    ok(!find_wan_service("not xml at all <<<", "http://10.0.0.1/").ok, "garbage: not ok, no crash");

    // ── SOAP ──
    const std::string body = soap_body("urn:schemas-upnp-org:service:WANIPConnection:1", "AddPortMapping",
                                       {{"NewRemoteHost", ""}, {"NewPortMappingDescription", "Hormiga <&> \"x\""}});
    ok(body ==
           "<?xml version=\"1.0\"?>\r\n<s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" "
           "s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body>"
           "<u:AddPortMapping xmlns:u=\"urn:schemas-upnp-org:service:WANIPConnection:1\">"
           "<NewRemoteHost></NewRemoteHost><NewPortMappingDescription>Hormiga &lt;&amp;&gt; &quot;x&quot;"
           "</NewPortMappingDescription></u:AddPortMapping></s:Body></s:Envelope>\r\n",
       "soap_body: the exact envelope, values escaped");
    const std::string req = soap_request("http://192.168.0.1:49152/ctl/IPConn",
                                         "urn:schemas-upnp-org:service:WANIPConnection:1", "GetExternalIPAddress", {});
    const std::string eb = soap_body("urn:schemas-upnp-org:service:WANIPConnection:1", "GetExternalIPAddress", {});
    ok(req == "POST /ctl/IPConn HTTP/1.1\r\nHOST: 192.168.0.1:49152\r\nCONTENT-TYPE: text/xml; charset=\"utf-8\"\r\n"
              "SOAPACTION: \"urn:schemas-upnp-org:service:WANIPConnection:1#GetExternalIPAddress\"\r\n"
              "CONTENT-LENGTH: " + std::to_string(eb.size()) + "\r\nCONNECTION: close\r\n\r\n" + eb,
       "soap_request: the exact HTTP request");
    ok(soap_request("not a url", "t", "A", {}).empty(), "a bad control URL gives an empty request");

    auto add = add_port_mapping_args(4243, "TCP", 4242, "192.168.0.20", "Hormiga station", 3600);
    ok(add.size() == 8 && add[0].first == "NewRemoteHost" && add[0].second.empty() && add[1].first == "NewExternalPort" &&
           add[1].second == "4243" && add[2].first == "NewProtocol" && add[2].second == "TCP" &&
           add[3].first == "NewInternalPort" && add[3].second == "4242" && add[4].first == "NewInternalClient" &&
           add[4].second == "192.168.0.20" && add[5].first == "NewEnabled" && add[5].second == "1" &&
           add[6].first == "NewPortMappingDescription" && add[6].second == "Hormiga station" &&
           add[7].first == "NewLeaseDuration" && add[7].second == "3600",
       "AddPortMapping's arguments, in the order the standard requires");
    auto del = delete_port_mapping_args(4243, "UDP");
    ok(del.size() == 3 && del[0].first == "NewRemoteHost" && del[1].second == "4243" && del[2].second == "UDP",
       "DeletePortMapping's arguments");

    SoapReply ip = parse_soap_reply(
        "HTTP/1.1 200 OK\r\nContent-Type: text/xml\r\n\r\n<?xml version=\"1.0\"?><s:Envelope "
        "xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\"><s:Body><u:GetExternalIPAddressResponse "
        "xmlns:u=\"urn:schemas-upnp-org:service:WANIPConnection:1\"><NewExternalIPAddress>100.64.12.5"
        "</NewExternalIPAddress></u:GetExternalIPAddressResponse></s:Body></s:Envelope>");
    ok(ip.status == 200 && ip.ok && ip.values.count("NewExternalIPAddress") &&
           ip.values.at("NewExternalIPAddress") == "100.64.12.5",
       "a 200 reply's values");
    auto chunk = [](const std::string& s) {
        char n[16];
        std::snprintf(n, sizeof n, "%zx", s.size());
        return std::string(n) + "\r\n" + s + "\r\n";
    };
    SoapReply chunked = parse_soap_reply("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n" +
                                         chunk("<r><m:XResponse xmlns:m=\"\">") +
                                         chunk("<NewA>1</NewA><NewB>two</NewB></m:XRe") + chunk("sponse></r") +
                                         chunk(">") + "0\r\n\r\n");
    ok(chunked.ok && chunked.values.count("NewA") && chunked.values.at("NewA") == "1" && chunked.values.at("NewB") == "two",
       "a chunked reply is reassembled");
    SoapReply fault = parse_soap_reply(
        "HTTP/1.1 500 Internal Server Error\r\n\r\n<s:Envelope><s:Body><s:Fault><faultcode>s:Client</faultcode>"
        "<faultstring>UPnPError</faultstring><detail><UPnPError xmlns=\"urn:schemas-upnp-org:control-1-0\">"
        "<errorCode>718</errorCode><errorDescription>ConflictInMappingEntry</errorDescription></UPnPError>"
        "</detail></s:Fault></s:Body></s:Envelope>");
    ok(fault.status == 500 && !fault.ok && fault.error_code == 718 && fault.error_description == "ConflictInMappingEntry",
       "a fault: status, code, description");
    ok(!parse_soap_reply("garbage").ok && parse_soap_reply("garbage").status == 0, "garbage: status 0");
    // Bounds found on import: a forged chunk size must not wrap, and HTTP/1.0 is a reply too.
    SoapReply wrap = parse_soap_reply("HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"
                                      "ffffffffffffffff\r\n<a>x</a>\r\n0\r\n\r\n");
    ok(wrap.status == 200 && wrap.values.empty(), "a chunk size near 2^64 ends the body instead of wrapping");
    SoapReply h10 = parse_soap_reply("HTTP/1.0 200 OK\r\n\r\n<u:XResponse><NewC>3</NewC></u:XResponse>");
    ok(h10.ok && h10.values.count("NewC") && h10.values.at("NewC") == "3", "an HTTP/1.0 reply is read");
    ok(std::string(upnp_error_text(725)).find("ermanent") != std::string::npos, "725: only permanent leases");
    ok(std::string(upnp_error_text(606)).find("uthori") != std::string::npos, "606: not authorized");
    ok(std::string(upnp_error_text(718)).find("onflict") != std::string::npos, "718: conflict");
    ok(std::string(upnp_error_text(12345)).size() > 0, "an unknown code still reads as something");

    std::printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
