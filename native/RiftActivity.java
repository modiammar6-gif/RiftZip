package org.libsdl.app;
import java.net.*;
import java.io.*;
import org.json.JSONObject;

public class RiftActivity extends SDLActivity {
    public static String latestRift() {
        try {
            HttpURLConnection c = (HttpURLConnection)new URL("https://api.github.com/repos/modiammar6-gif/RiftZip/releases/latest").openConnection();
            c.setRequestProperty("User-Agent","RiftZip/0.2");
            c.setConnectTimeout(3500);
            c.setReadTimeout(3500);
            try (BufferedReader in = new BufferedReader(new InputStreamReader(c.getInputStream(),"UTF-8"))) {
                StringBuilder data = new StringBuilder();
                String line;
                while ((line = in.readLine()) != null && data.length()<262144) data.append(line);
                return new JSONObject(data.toString()).optString("tag_name","");
            } finally { c.disconnect(); }
        } catch(Exception e) { return ""; }
    }
}
