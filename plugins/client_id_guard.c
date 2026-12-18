#include <mosquitto.h>


struct mapping {
    const char *client_id;
    char username[256];
};

static struct mapping mappings[] = {
    {"producer", ""},
    {"alarm-receiver", ""},
    {"apiDevices", ""},
};

static int equal(const char *left, const char *right) {
    if (!left || !right) {
        return 0;
    }
    while (*left && *left == *right) {
        ++left;
        ++right;
    }
    return *left == *right;
}

static int authorize(int event, void *event_data, void *userdata) {
    (void)event;
    (void)userdata;
    const struct mosquitto_evt_basic_auth *auth = event_data;
    const char *client_id = mosquitto_client_id(auth->client);

    for (unsigned i = 0; i < sizeof mappings / sizeof mappings[0]; ++i) {
        if (equal(client_id, mappings[i].client_id) != equal(auth->username, mappings[i].username)) {
            return MOSQ_ERR_AUTH;
        }
    }
    // The broker still validates the password with its password file.
    return MOSQ_ERR_PLUGIN_DEFER;
}

int mosquitto_plugin_version(int count, const int *versions) {
    for (int i = 0; i < count; ++i) {
        if (versions[i] == 5) {
            return 5;
        }
    }
    return -1;
}

int mosquitto_plugin_init(mosquitto_plugin_id_t *id, void **userdata, struct mosquitto_opt *options, int count) {
    (void)userdata;
    const unsigned mapping_count = sizeof mappings / sizeof mappings[0];
    if (count != (int)mapping_count) {
        return MOSQ_ERR_INVAL;
    }
    for (unsigned i = 0; i < mapping_count; ++i) {
        mappings[i].username[0] = '\0';
        for (int j = 0; j < count; ++j) {
            if (!equal(options[j].key, mappings[i].client_id)) {
                continue;
            }
            const char *username = options[j].value;
            if (!username || !*username) {
                return MOSQ_ERR_INVAL;
            }
            unsigned length = 0;
            while (username[length] && length < sizeof mappings[i].username - 1) {
                mappings[i].username[length] = username[length];
                ++length;
            }
            if (username[length]) {
                return MOSQ_ERR_INVAL;
            }
            mappings[i].username[length] = '\0';
        }
        if (!mappings[i].username[0]) {
            return MOSQ_ERR_INVAL;
        }
        for (unsigned j = 0; j < i; ++j) {
            if (equal(mappings[i].username, mappings[j].username)) {
                return MOSQ_ERR_INVAL;
            }
        }
    }
    return mosquitto_callback_register(id, MOSQ_EVT_BASIC_AUTH, authorize, 0, 0);
}

int mosquitto_plugin_cleanup(void *userdata, struct mosquitto_opt *options, int count) {
    (void)userdata;
    (void)options;
    (void)count;
    return MOSQ_ERR_SUCCESS;
}
