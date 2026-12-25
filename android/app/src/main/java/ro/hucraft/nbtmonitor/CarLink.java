// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the car's network among the phone's networks: it has no internet, so it has to be asked for by name
package ro.hucraft.nbtmonitor;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.LinkAddress;
import android.net.LinkProperties;
import android.net.Network;

final class CarLink {
    private final ConnectivityManager networks;

    CarLink(Context context) {
        networks = context.getSystemService(ConnectivityManager.class);
    }

    private static String carAddressOf(LinkProperties properties) {
        if (properties == null) return null;
        for (LinkAddress address : properties.getLinkAddresses()) {
            String text = address.getAddress().getHostAddress();
            if (text != null && text.startsWith("169.254.")) return text;
        }
        return null;
    }

    @SuppressWarnings("deprecation")
    private Network find() {
        for (Network network : networks.getAllNetworks()) {
            if (carAddressOf(networks.getLinkProperties(network)) != null) return network;
        }
        return null;
    }

    String address() {
        Network car = find();
        return car == null ? null : carAddressOf(networks.getLinkProperties(car));
    }

    // every socket made from now on goes over the car's network; with no such network, the usual way
    void bind() {
        networks.bindProcessToNetwork(find());
    }

    void release() {
        networks.bindProcessToNetwork(null);
    }
}
